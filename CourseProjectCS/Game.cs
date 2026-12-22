using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Numerics;
using System.Text;

namespace Chess
{
    public class Game
    {
        private Board _board = new();
        private Player _white = new(PieceColor.White);
        private Player _black = new(PieceColor.Black);
        private Player _current;

        private readonly List<Wizard> _wizards = new();
        private readonly Random _rng = new();
        private readonly Dictionary<string, int> _capturedStats = new();

        private bool _gameOver;
        private string _winner = string.Empty;

        private bool _promotionPending;
        private Position _promotionPos;
        private PieceColor _promotionColor;

        private bool _enPassantAvailable;
        private Position _enPassantTarget;
        private Position _enPassantPawnPos;

        private MoveRecord? _lastRecord;

        public Game()
        {
            _current = _white;
        }

        public Player CurrentPlayer => _current;
        public Player Opponent => ReferenceEquals(_current, _white) ? _black : _white;
        public bool IsGameOver => _gameOver;
        public string Winner => _winner;

        public static double CalculatePercentage<T>(T part, T total) where T : INumber<T>
        {
            if (total == T.Zero) return 0;
            return 100.0 * double.CreateChecked(part) / double.CreateChecked(total);
        }

        public void Setup()
        {
            SetupPieces();
            SetupWizards();
        }

        private void SetupPieces()
        {
            void Place(Player player, PieceType type, Position pos)
            {
                BasePiece piece = type switch
                {
                    PieceType.Pawn => new Pawn(player.Color, pos),
                    PieceType.Knight => new Knight(player.Color, pos),
                    PieceType.Bishop => new Bishop(player.Color, pos),
                    PieceType.Rook => new Rook(player.Color, pos),
                    PieceType.Queen => new Queen(player.Color, pos),
                    PieceType.King => new King(player.Color, pos),
                    _ => throw new ArgumentOutOfRangeException(nameof(type))
                };
                player.RegisterPiece(piece);
                _board.PlacePiece(piece, pos);
            }

            PieceType[] backRank =
            {
                PieceType.Rook, PieceType.Knight, PieceType.Bishop, PieceType.Queen,
                PieceType.King, PieceType.Bishop, PieceType.Knight, PieceType.Rook
            };

            for (int i = 0; i < 8; ++i)
            {
                Place(_white, backRank[i], new Position(0, i + 1));
                Place(_white, PieceType.Pawn, new Position(1, i + 1));
                Place(_black, PieceType.Pawn, new Position(6, i + 1));
                Place(_black, backRank[i], new Position(7, i + 1));
            }
        }

        private void SetupWizards()
        {
            var w1 = new Wizard(0, new Position(3, 0), +1);
            var w2 = new Wizard(1, new Position(4, 9), -1);
            _board.SetWizard(w1.Position, w1);
            _board.SetWizard(w2.Position, w2);
            _wizards.Add(w1);
            _wizards.Add(w2);
        }

        private void DestroyPiece(Position p)
        {
            BasePiece? piece = _board.GetPiece(p);
            if (piece == null) return;
            Player owner = piece.Color == PieceColor.White ? _white : _black;
            owner.UnregisterPiece(piece);
            _board.RemovePiece(p);
        }

        private void RegisterCapture(string typeName)
        {
            _capturedStats[typeName] = _capturedStats.GetValueOrDefault(typeName) + 1;
        }

        private void RemoveWizard(Wizard w) => _wizards.Remove(w);

        private void SpawnWizard(int row, int col, int dir)
        {
            if (row < 0 || row >= BoardConstants.Rows) return;
            var pos = new Position(row, col);
            if (!_board.InBounds(pos)) return;
            if (_board.GetWizard(pos) != null) return;

            if (_board.GetPiece(pos) != null) DestroyPiece(pos);
            if (_board.GetArtifact(pos) != null) _board.RemoveArtifact(pos);

            var wiz = new Wizard(_wizards.Count, pos, dir);
            _wizards.Add(wiz);
            _board.SetWizard(pos, wiz);
        }

        private int FindFreeColumn(int row, int preferredCol)
        {
            if (row < 0 || row >= BoardConstants.Rows) return -1;
            for (int offset = 0; offset < BoardConstants.Cols; ++offset)
            {
                int left = preferredCol - offset;
                if (left >= 0 && _board.GetWizard(new Position(row, left)) == null)
                    return left;
                if (offset != 0)
                {
                    int right = preferredCol + offset;
                    if (right < BoardConstants.Cols && _board.GetWizard(new Position(row, right)) == null)
                        return right;
                }
            }
            return -1;
        }

        private void SpawnWizardPair(int preferredCol)
        {
            int minRow = BoardConstants.Rows;
            int maxRow = -1;
            foreach (var w in _wizards)
            {
                int r = w.Position.Row;
                if (r < minRow) minRow = r;
                if (r > maxRow) maxRow = r;
            }
            if (maxRow < 0) return;

            int newTopRow = minRow - 1;
            int newBottomRow = maxRow + 1;

            if (newTopRow >= 0)
            {
                int col = FindFreeColumn(newTopRow, preferredCol);
                if (col != -1) SpawnWizard(newTopRow, col, -1);
            }
            if (newBottomRow < BoardConstants.Rows)
            {
                int col = FindFreeColumn(newBottomRow, preferredCol);
                if (col != -1) SpawnWizard(newBottomRow, col, +1);
            }
        }

        private void MoveWizard(Wizard w)
        {
            Position old = w.Position;
            int dir = w.Direction;
            int nextCol = old.Col + dir;

            if (nextCol < 0 || nextCol >= BoardConstants.Cols)
            {
                dir = -dir;
                w.Direction = dir;
                nextCol = old.Col + dir;
            }

            var next = new Position(old.Row, nextCol);
            if (!_board.InBounds(next)) return;
            if (_board.GetWizard(next) != null) return;

            BasePiece? piece = _board.GetPiece(next);
            if (piece != null)
            {
                if (piece.HasShield)
                {
                    piece.SetShield(false);
                    return;
                }
                DestroyPiece(next);
            }

            Artifact? art = _board.GetArtifact(next);
            bool boost = false;
            if (art != null)
            {
                if (art.Type == ArtifactType.Boost) boost = true;
                _board.RemoveArtifact(next);
            }

            _board.SetWizard(old, null);
            _board.SetWizard(next, w);
            w.Position = next;
            w.IncrementMoveCount();

            if (boost) SpawnWizardPair(next.Col);

            if (w.MoveCount % 2 == 1)
            {
                if (_board.IsCompletelyFree(old))
                    _board.PlaceArtifact(Artifact.CreateRandom(_rng), old);
            }
        }

        private bool IsSquareAttacked(Position pos, PieceColor byColor)
        {
            foreach (var piece in _board.GetAllPieces().Where(p => p.Color == byColor))
            {
                if (piece.Type == PieceType.Pawn)
                {
                    int dir = byColor == PieceColor.White ? 1 : -1;
                    int r = piece.Position.Row + dir;
                    if (r == pos.Row &&
                        (piece.Position.Col - 1 == pos.Col || piece.Position.Col + 1 == pos.Col))
                        return true;
                }
                else
                {
                    if (piece.GetValidMoves(_board).Contains(pos)) return true;
                }
            }
            return false;
        }

        private bool IsKingInCheck(PieceColor color)
        {
            BasePiece? king = _board.GetAllPieces()
                .FirstOrDefault(p => p.Color == color && p.Type == PieceType.King);
            if (king == null) return true;

            PieceColor opposite = color == PieceColor.White ? PieceColor.Black : PieceColor.White;
            return IsSquareAttacked(king.Position, opposite);
        }

        private bool IsMoveLegal(BasePiece? piece, Position from, Position to)
        {
            if (piece == null) return false;
            if (!piece.GetValidMoves(_board).Contains(to)) return false;

            BasePiece? target = _board.GetPiece(to);
            if (target != null && target.Type == PieceType.King) return false;

            Wizard? wiz = _board.GetWizard(to);
            if (wiz != null && !piece.HasBoostActive) return false;

            BasePiece? moving = _board.RemovePiece(from);
            if (moving == null) return false;

            Wizard? savedWizard = _board.GetWizard(to);
            if (savedWizard != null) _board.SetWizard(to, null);

            BasePiece? captured = _board.RemovePiece(to);
            _board.PlacePiece(moving, to);

            bool inCheck = IsKingInCheck(piece.Color);

            BasePiece? back = _board.RemovePiece(to);
            if (back != null) _board.PlacePiece(back, from);
            if (captured != null) _board.PlacePiece(captured, to);
            if (savedWizard != null) _board.SetWizard(to, savedWizard);

            return !inCheck;
        }

        private bool HasAnyLegalMove(PieceColor color)
        {
            foreach (var piece in _board.GetAllPieces().Where(p => p.Color == color))
            {
                foreach (var to in piece.GetValidMoves(_board))
                {
                    if (IsMoveLegal(piece, piece.Position, to)) return true;
                }
            }
            return false;
        }

        private void CheckKings()
        {
            if (_gameOver) return;

            bool whiteKing = _board.GetAllPieces()
                .Any(p => p.Color == PieceColor.White && p.Type == PieceType.King);
            bool blackKing = _board.GetAllPieces()
                .Any(p => p.Color == PieceColor.Black && p.Type == PieceType.King);

            bool wizardsAlive = _wizards.Count > 0;

            if (!whiteKing)
            {
                _gameOver = true;
                _winner = wizardsAlive ? "Волшебники" : "Чёрные";
            }
            else if (!blackKing)
            {
                _gameOver = true;
                _winner = wizardsAlive ? "Волшебники" : "Белые";
            }
        }

        private void CheckVictory()
        {
            CheckKings();
            if (_gameOver) return;

            if (!HasAnyLegalMove(_current.Color))
            {
                _gameOver = true;
                bool wizardsAlive = _wizards.Count > 0;
                _winner = wizardsAlive
                    ? "Волшебники"
                    : BoardConstants.ColorToString(Opponent.Color);
            }
        }

        private void ProcessWizardTurn()
        {
            var current = _wizards.ToList();
            foreach (var w in current)
                MoveWizard(w);
        }

        private void NextTurn()
        {
            _current = ReferenceEquals(_current, _white) ? _black : _white;
        }

        private bool TryMove(Position from, Position to)
        {
            _lastRecord = null;
            BasePiece? piece = _board.GetPiece(from);
            if (piece == null) throw new InvalidMoveException("на исходной клетке нет фигуры");
            if (piece.Color != _current.Color)
                throw new InvalidMoveException("это не ваша фигура");

            bool epAvailable = _enPassantAvailable;
            Position epTarget = _enPassantTarget;
            Position epPawnPos = _enPassantPawnPos;
            _enPassantAvailable = false;

            if (piece.Type == PieceType.King && Math.Abs(to.Col - from.Col) == 2)
            {
                if (!_board.InBounds(to))
                    throw new InvalidMoveException("клетка за пределами доски");
                return TryCastle(from, to);
            }

            BasePiece? target = _board.GetPiece(to);
            if (target != null && target.Type == PieceType.King)
                throw new InvalidMoveException("короля взять нельзя");

            if (epAvailable && piece.Type == PieceType.Pawn &&
                to == epTarget && target == null)
            {
                return TryEnPassant(from, to, epPawnPos);
            }

            if (!piece.GetValidMoves(_board).Contains(to))
                throw new InvalidMoveException("фигура не может так пойти: путь занят или ход не по правилам");

            if (target != null && target.HasShield)
            {
                if (IsKingInCheck(_current.Color))
                    throw new InvalidMoveException("нельзя атаковать: ваш король под шахом");
                target.SetShield(false);
                _current.AddMana(new Mana(target.ManaCost));
                _lastRecord = new MoveActionRecord(
                    piece.Color, piece.TypeName, from, to, target.TypeName + " (щит)");
                return true;
            }

            Wizard? wiz = _board.GetWizard(to);
            if (wiz != null && !piece.HasBoostActive)
                throw new WizardCaptureException();

            if (!IsMoveLegal(piece, from, to))
                throw new InvalidMoveException("после хода ваш король окажется под шахом");

            if (wiz != null)
            {
                _board.SetWizard(to, null);
                RemoveWizard(wiz);
                piece.SetBoostActive(false);
            }

            string? capturedName = null;
            if (target != null)
            {
                capturedName = target.TypeName;
                int manaCost = target.ManaCost;
                Opponent.UnregisterPiece(target);
                _board.RemovePiece(to);
                _current.AddMana(new Mana(manaCost));
                RegisterCapture(target.TypeName);
            }

            BasePiece? moving = _board.RemovePiece(from);
            if (moving != null) _board.PlacePiece(moving, to);
            piece.SetHasMoved(true);

            Artifact? art = _board.GetArtifact(to);
            if (art != null)
            {
                Artifact? artifact = _board.RemoveArtifact(to);
                if (artifact != null) _current.AddArtifact(artifact);
            }

            if (piece.Type == PieceType.Pawn && Math.Abs(to.Row - from.Row) == 2)
            {
                _enPassantAvailable = true;
                int dir = piece.Color == PieceColor.White ? 1 : -1;
                _enPassantTarget = new Position(from.Row + dir, from.Col);
                _enPassantPawnPos = to;
            }

            if (piece.Type == PieceType.Pawn)
            {
                int lastRow = piece.Color == PieceColor.White ? 7 : 0;
                if (to.Row == lastRow)
                {
                    _promotionPending = true;
                    _promotionPos = to;
                    _promotionColor = piece.Color;
                }
            }

            _lastRecord = new MoveActionRecord(piece.Color, piece.TypeName, from, to, capturedName);
            return true;
        }

        private bool TryEnPassant(Position from, Position to, Position capturedPawnPos)
        {
            BasePiece? pawn = _board.GetPiece(from);
            if (pawn == null || pawn.Type != PieceType.Pawn) return false;
            if (pawn.Color != _current.Color) return false;

            int dir = pawn.Color == PieceColor.White ? 1 : -1;
            if (to.Row != from.Row + dir || Math.Abs(to.Col - from.Col) != 1)
                throw new InvalidMoveException("взятие на проходе возможно только по диагонали на одну клетку");

            if (capturedPawnPos != new Position(from.Row, to.Col))
                throw new InvalidMoveException("некорректное взятие на проходе");

            BasePiece? captured = _board.GetPiece(capturedPawnPos);
            if (captured == null || captured.Type != PieceType.Pawn)
                throw new InvalidMoveException("нет пешки для взятия на проходе");
            if (captured.Color == _current.Color)
                throw new InvalidMoveException("нельзя взять свою пешку");

            if (!_board.IsFreeForPiece(to))
                throw new InvalidMoveException("клетка для взятия на проходе занята");

            if (captured.HasShield)
            {
                if (IsKingInCheck(_current.Color))
                    throw new InvalidMoveException("нельзя атаковать: ваш король под шахом");
                captured.SetShield(false);
                _current.AddMana(new Mana(captured.ManaCost));
                _lastRecord = new EnPassantRecord(pawn.Color, from, to, capturedPawnPos);
                return true;
            }

            BasePiece? moving = _board.RemovePiece(from);
            BasePiece? capturedPtr = _board.RemovePiece(capturedPawnPos);
            if (moving != null) _board.PlacePiece(moving, to);

            bool inCheck = IsKingInCheck(_current.Color);
            BasePiece? back = _board.RemovePiece(to);
            if (back != null) _board.PlacePiece(back, from);
            if (capturedPtr != null) _board.PlacePiece(capturedPtr, capturedPawnPos);

            if (inCheck)
                throw new InvalidMoveException("после взятия на проходе ваш король окажется под шахом");

            BasePiece? realMoving = _board.RemovePiece(from);
            BasePiece? realCaptured = _board.RemovePiece(capturedPawnPos);
            if (realMoving != null) _board.PlacePiece(realMoving, to);
            pawn = _board.GetPiece(to);
            if (pawn != null) pawn.SetHasMoved(true);

            if (realCaptured != null)
            {
                int manaCost = realCaptured.ManaCost;
                Opponent.UnregisterPiece(realCaptured);
                _current.AddMana(new Mana(manaCost));
                RegisterCapture(realCaptured.TypeName);
            }

            Artifact? art = _board.GetArtifact(to);
            if (art != null)
            {
                Artifact? artifact = _board.RemoveArtifact(to);
                if (artifact != null) _current.AddArtifact(artifact);
            }

            _lastRecord = new EnPassantRecord(pawn?.Color ?? _current.Color, from, to, capturedPawnPos);
            return true;
        }

        private bool TryCastle(Position from, Position to)
        {
            BasePiece? king = _board.GetPiece(from);
            if (king == null || king.Type != PieceType.King)
                throw new InvalidMoveException("рокировка возможна только королём");
            if (king.Color != _current.Color)
                throw new InvalidMoveException("это не ваш король");
            if (king.HasMoved)
                throw new InvalidMoveException("король уже двигался, рокировка невозможна");
            if (to.Row != from.Row)
                throw new InvalidMoveException("рокировка выполняется по горизонтали");

            int direction = to.Col > from.Col ? 1 : -1;
            int rookCol = direction > 0 ? from.Col + 3 : from.Col - 4;
            var rookPos = new Position(from.Row, rookCol);

            BasePiece? rook = _board.GetPiece(rookPos);
            if (rook == null || rook.Type != PieceType.Rook || rook.Color != king.Color)
                throw new InvalidMoveException("нет подходящей ладьи для рокировки");
            if (rook.HasMoved)
                throw new InvalidMoveException("ладья уже двигалась, рокировка невозможна");

            for (int c = from.Col + direction; c != rookCol; c += direction)
            {
                var p = new Position(from.Row, c);
                if (!_board.IsFreeForPiece(p))
                    throw new InvalidMoveException("между королём и ладьёй есть фигуры");
            }

            Position kingTo = to;
            var rookTo = new Position(from.Row, to.Col - direction);
            if (!_board.IsFreeForPiece(kingTo))
                throw new InvalidMoveException("клетка для короля при рокировке занята");
            if (!_board.IsFreeForPiece(rookTo))
                throw new InvalidMoveException("клетка для ладьи при рокировке занята");

            PieceColor enemy = king.Color == PieceColor.White ? PieceColor.Black : PieceColor.White;
            if (IsSquareAttacked(from, enemy))
                throw new InvalidMoveException("король под шахом, рокировка невозможна");
            if (IsSquareAttacked(new Position(from.Row, from.Col + direction), enemy))
                throw new InvalidMoveException("король проходит через атакованную клетку");
            if (IsSquareAttacked(to, enemy))
                throw new InvalidMoveException("король окажется на атакованной клетке");

            BasePiece? movingKing = _board.RemovePiece(from);
            BasePiece? movingRook = _board.RemovePiece(rookPos);
            if (movingKing != null) _board.PlacePiece(movingKing, kingTo);
            if (movingRook != null) _board.PlacePiece(movingRook, rookTo);

            king = _board.GetPiece(kingTo);
            rook = _board.GetPiece(rookTo);
            king?.SetHasMoved(true);
            rook?.SetHasMoved(true);

            Artifact? artKing = _board.GetArtifact(kingTo);
            if (artKing != null)
            {
                Artifact? a = _board.RemoveArtifact(kingTo);
                if (a != null) _current.AddArtifact(a);
            }
            Artifact? artRook = _board.GetArtifact(rookTo);
            if (artRook != null)
            {
                Artifact? a = _board.RemoveArtifact(rookTo);
                if (a != null) _current.AddArtifact(a);
            }

            bool kingSide = direction > 0;
            _lastRecord = new CastleRecord(king?.Color ?? _current.Color, kingSide);
            return true;
        }

        private bool TryUseArtifact(int index, ReadOnlySpan<Position> targets)
        {
            _lastRecord = null;
            Player player = _current;
            if (index < 0 || index >= player.Inventory.Count) return false;

            Artifact art = player.Inventory[index];

            if (art.Type == ArtifactType.Teleport)
            {
                if (targets.Length != 2) return false;
                BasePiece? piece = _board.GetPiece(targets[0]);
                if (piece == null) return false;
                if (!_board.IsCompletelyFree(targets[1])) return false;

                BasePiece? moving = _board.RemovePiece(targets[0]);
                if (moving != null) _board.PlacePiece(moving, targets[1]);
                bool inCheck = IsKingInCheck(player.Color);
                BasePiece? back = _board.RemovePiece(targets[1]);
                if (back != null) _board.PlacePiece(back, targets[0]);
                if (inCheck) return false;
            }
            else if (art.Type == ArtifactType.Exchange)
            {
                if (targets.Length != 2) return false;
                BasePiece? a = _board.GetPiece(targets[0]);
                BasePiece? b = _board.GetPiece(targets[1]);
                if (a == null || b == null) return false;
                if (a.Color != player.Color || b.Color != player.Color) return false;

                _board.SwapPieces(a, b);
                bool inCheck = IsKingInCheck(player.Color);
                _board.SwapPieces(a, b);
                if (inCheck) return false;
            }

            bool ok = player.UseArtifact(index, _board, targets);
            if (ok)
            {
                if (art.Type == ArtifactType.Teleport || art.Type == ArtifactType.Exchange)
                    _enPassantAvailable = false;

                string details;
                if (targets.Length > 0)
                {
                    var sb = new StringBuilder();
                    for (int i = 0; i < targets.Length; ++i)
                    {
                        if (i > 0) sb.Append(", ");
                        sb.Append(targets[i].ToNotation());
                    }
                    details = sb.ToString();
                }
                else
                {
                    details = "без цели";
                }

                _lastRecord = new ArtifactRecord(player.Color, art.Name, details);
            }
            return ok;
        }

        private void HandlePromotion(GameLogger logger)
        {
            if (!_promotionPending) return;

            Console.Write("Пешка достигла последней горизонтали. Превратить в (Q/R/B/N): ");
            string? answer = Console.ReadLine();

            PieceType type = PieceType.Queen;
            if (!string.IsNullOrWhiteSpace(answer))
            {
                char c = char.ToUpperInvariant(answer.Trim()[0]);
                if (c == 'R') type = PieceType.Rook;
                else if (c == 'B') type = PieceType.Bishop;
                else if (c == 'N') type = PieceType.Knight;
            }

            BasePiece? pawn = _board.GetPiece(_promotionPos);
            if (pawn != null)
            {
                Player owner = _promotionColor == PieceColor.White ? _white : _black;
                owner.UnregisterPiece(pawn);
                _board.RemovePiece(_promotionPos);

                BasePiece newPiece = type switch
                {
                    PieceType.Rook => new Rook(_promotionColor, _promotionPos),
                    PieceType.Bishop => new Bishop(_promotionColor, _promotionPos),
                    PieceType.Knight => new Knight(_promotionColor, _promotionPos),
                    _ => new Queen(_promotionColor, _promotionPos)
                };
                owner.RegisterPiece(newPiece);
                _board.PlacePiece(newPiece, _promotionPos);
                logger.Log(new PromotionRecord(_promotionColor, _promotionPos, type));
            }

            _promotionPending = false;
        }

        private string CompleteTurn(GameLogger logger)
        {
            if (_lastRecord != null)
            {
                logger.Log(_lastRecord);
                _lastRecord = null;
            }

            HandlePromotion(logger);

            bool hadWizards = _wizards.Count > 0;
            if (hadWizards) ProcessWizardTurn();
            CheckKings();

            if (!_gameOver)
            {
                NextTurn();
                return _wizards.Count == 0
                    ? $"Сделано. Волшебники побеждены! Очередь: {BoardConstants.ColorToString(_current.Color)}"
                    : $"Сделано. Волшебники сходили. Очередь: {BoardConstants.ColorToString(_current.Color)}";
            }
            return "Сделано. Партия завершена.";
        }

        public void PrintStatus()
        {
            Console.WriteLine($"Очередь: {BoardConstants.ColorToString(_current.Color)}");

            void PrintPlayer(string label, Player p)
            {
                Console.WriteLine($"  {label}: мана {p.Mana.Amount}, артефактов: {p.Inventory.Count}");
                for (int i = 0; i < p.Inventory.Count; ++i)
                {
                    var inv = p.Inventory[i];
                    Console.WriteLine($"    [{i}] {inv.Name} ({inv.Cost} маны)");
                }

                var effects = p.Pieces
                    .OrderBy(piece => piece)
                    .Select(piece =>
                    {
                        string flags = "";
                        if (piece.HasShield) flags += " щит";
                        if (piece.HasBoostActive) flags += " усиление";
                        return (piece, flags);
                    })
                    .Where(x => !string.IsNullOrEmpty(x.flags))
                    .Select(x => $"{x.piece.TypeName} {x.piece.Position.ToNotation()}:{x.flags}")
                    .ToList();

                if (effects.Count > 0)
                    Console.WriteLine("    Эффекты на фигурах: " + string.Join(" | ", effects));
            }

            PrintPlayer("Белые", _white);
            PrintPlayer("Чёрные", _black);
            Console.WriteLine($"  Волшебников на доске: {_wizards.Count}");

            if (_capturedStats.Count > 0)
            {
                string stats = string.Join(", ",
                    _capturedStats.OrderBy(kv => kv.Key).Select(kv => $"{kv.Key}: {kv.Value}"));
                Console.WriteLine($"  Захвачено: {stats}");
            }

            int occupied = 0;
            for (int r = 0; r < BoardConstants.Rows; ++r)
            {
                for (int c = 0; c < BoardConstants.Cols; ++c)
                {
                    var cell = _board.GetCell(new Position(r, c));
                    if (cell.Piece != null || cell.Wizard != null || cell.Artifact != null)
                        occupied++;
                }
            }
            double percent = CalculatePercentage(occupied, BoardConstants.Rows * BoardConstants.Cols);
            Console.WriteLine($"  Заполненность доски: {percent:F1}% ({occupied}/{BoardConstants.Rows * BoardConstants.Cols})");
        }

        public string HelpText()
        {
            var sb = new StringBuilder();
            sb.AppendLine("Команды:");
            sb.AppendLine("  e4 d5 / e4-d5 / move e4 d5  - ход фигурой: откуда и куда (столбцы a..j, строки 1..8)");
            sb.AppendLine("  f1 h1 / f1 d1               - рокировка: король на 2 клетки по горизонтали");
            sb.AppendLine("  use idx e4                  - применить Щит или Усиление на фигуру в e4");
            sb.AppendLine("  use idx e4 d5               - применить Обмен или Телепорт (две клетки)");
            sb.AppendLine("  use idx                     - применить Источник");
            sb.AppendLine("  status                      - очередь, мана, инвентарь и эффекты на фигурах");
            sb.AppendLine("  board                       - перерисовать доску");
            sb.AppendLine("  help                        - эта справка");
            sb.AppendLine("  quit                        - выход из игры");
            sb.AppendLine();
            sb.AppendLine("Что такое idx:");
            sb.AppendLine("  idx - номер артефакта в инвентаре игрока, начиная с 0.");
            sb.AppendLine("  Список артефактов с номерами выводит команда status: строки [0], [1], ...");
            sb.AppendLine();
            sb.AppendLine("После хода фигурой, Телепорта или Обмена волшебники сдвигаются сами,");
            sb.AppendLine("очередь переходит сопернику. Щит, Усиление и Источник очередь не завершают.");
            sb.AppendLine();
            sb.AppendLine("Особые правила:");
            sb.AppendLine("  Взятие на проходе: если пешка соперника пошла на 2 клетки,");
            sb.AppendLine("  ваша пешка может взять её диагонально на пройденную клетку.");
            sb.AppendLine("  Превращение пешки: на последней горизонтали программа спросит,");
            sb.AppendLine("  во что превратить (Q/R/B/N).");
            sb.AppendLine();
            sb.AppendLine("Обозначения на доске:");
            sb.AppendLine("  Белые фигуры: P - пешка, N - конь, B - слон, R - ладья, Q - ферзь, K - король");
            sb.AppendLine("  Чёрные фигуры: p - пешка, n - конь, b - слон, r - ладья, q - ферзь, k - король");
            sb.AppendLine("  W - волшебник");
            sb.AppendLine("  Артефакты: S - Щит, E - Обмен, U - Усиление, O - Источник, T - Телепорт");
            sb.AppendLine("  . - пустая клетка");
            sb.AppendLine();
            sb.Append("Эффекты на фигурах (щит, усиление) показаны в статусе.");
            return sb.ToString();
        }

        private static void ClearScreen()
        {
            try { Console.Clear(); }
            catch (IOException) { }
        }

        private static bool TryParsePosition(string token, out Position pos)
        {
            pos = default;
            if (token.Length < 2) return false;
            char colChar = char.ToLowerInvariant(token[0]);
            if (colChar < 'a' || colChar >= 'a' + BoardConstants.Cols) return false;
            int col = colChar - 'a';
            if (!int.TryParse(token.AsSpan(1), out int rowNum)) return false;
            int row = rowNum - 1;
            if (row < 0 || row >= BoardConstants.Rows) return false;
            pos = new Position(row, col);
            return true;
        }

        private static bool ParseTwoPositions(string text, out Position from, out Position to)
        {
            from = default;
            to = default;
            string normalized = text.Replace('-', ' ');
            var tokens = normalized.Split(' ', StringSplitOptions.RemoveEmptyEntries);
            if (tokens.Length < 2) return false;
            return TryParsePosition(tokens[0], out from) && TryParsePosition(tokens[1], out to);
        }

        private static bool WantsReplay(string? answer)
        {
            if (string.IsNullOrWhiteSpace(answer)) return false;
            char c = char.ToLowerInvariant(answer.Trim()[0]);
            return c == 'y' || c == 'д';
        }

        public void Run()
        {
            while (true)
            {
                using (var logger = new GameLogger())
                {
                    string lastMessage = "Шахматы с волшебниками. Введите help для справки.";

                    while (!_gameOver)
                    {
                        CheckVictory();
                        if (_gameOver) break;

                        ClearScreen();
                        _board.Print();
                        PrintStatus();
                        if (!string.IsNullOrEmpty(lastMessage))
                        {
                            Console.WriteLine(lastMessage);
                            lastMessage = string.Empty;
                        }

                        Console.Write("> ");
                        string? line = Console.ReadLine();
                        if (line == null) return;
                        if (line.Length == 0) continue;

                        string trimmed = line.Trim();
                        var parts = trimmed.Split(' ', StringSplitOptions.RemoveEmptyEntries);
                        string cmd = parts[0];

                        if (cmd == "quit")
                        {
                            lastMessage = "Выход из игры.";
                            break;
                        }
                        if (cmd == "help")
                        {
                            lastMessage = HelpText();
                            continue;
                        }
                        if (cmd == "board")
                        {
                            lastMessage = "Доска обновлена.";
                            continue;
                        }
                        if (cmd == "status")
                        {
                            lastMessage = "Статус обновлён.";
                            continue;
                        }
                        if (cmd == "end")
                        {
                            lastMessage = "Команда end не нужна: ход завершается сам после хода фигурой, Телепорта или Обмена.";
                            continue;
                        }

                        if (cmd == "move")
                        {
                            string rest = trimmed.Length > 4 ? trimmed[4..].Trim() : string.Empty;
                            if (!ParseTwoPositions(rest, out var from, out var to))
                            {
                                lastMessage = "Формат: move e4 d5 или move e4-d5";
                                continue;
                            }
                            try
                            {
                                if (TryMove(from, to))
                                    lastMessage = CompleteTurn(logger);
                            }
                            catch (ChessException ex)
                            {
                                lastMessage = "Ошибка: " + ex.Message;
                            }
                            continue;
                        }

                        if (cmd == "use")
                        {
                            if (parts.Length < 2 || !int.TryParse(parts[1], out int idx))
                            {
                                lastMessage = "Формат: use idx [a1] [b2]";
                                continue;
                            }
                            Player player = _current;
                            if (idx < 0 || idx >= player.Inventory.Count)
                            {
                                lastMessage = "Нет артефакта с таким индексом.";
                                continue;
                            }

                            Artifact art = player.Inventory[idx];
                            Position[] targets = new Position[2];
                            int targetCount = 0;

                            if (art.Type == ArtifactType.Shield || art.Type == ArtifactType.Boost)
                            {
                                if (parts.Length < 3 || !TryParsePosition(parts[2], out Position p))
                                {
                                    lastMessage = "Нужна клетка фигуры: use idx e4";
                                    continue;
                                }
                                targets[0] = p;
                                targetCount = 1;
                            }
                            else if (art.Type == ArtifactType.Exchange || art.Type == ArtifactType.Teleport)
                            {
                                if (parts.Length < 4 ||
                                    !TryParsePosition(parts[2], out Position p1) ||
                                    !TryParsePosition(parts[3], out Position p2))
                                {
                                    lastMessage = "Нужны две клетки: use idx e4 d5";
                                    continue;
                                }
                                targets[0] = p1;
                                targets[1] = p2;
                                targetCount = 2;
                            }

                            try
                            {
                                bool ok = TryUseArtifact(idx, targets.AsSpan(0, targetCount));
                                if (ok)
                                {
                                    bool endsTurn = art.Type == ArtifactType.Teleport ||
                                                    art.Type == ArtifactType.Exchange;
                                    if (endsTurn)
                                    {
                                        lastMessage = CompleteTurn(logger);
                                    }
                                    else
                                    {
                                        if (_lastRecord != null)
                                        {
                                            logger.Log(_lastRecord);
                                            _lastRecord = null;
                                        }
                                        lastMessage = "Артефакт применён. Можно сделать ход.";
                                    }
                                }
                                else
                                {
                                    lastMessage = "Не удалось применить артефакт.";
                                }
                            }
                            catch (ChessException ex)
                            {
                                lastMessage = "Ошибка: " + ex.Message;
                            }
                            continue;
                        }

                        if (ParseTwoPositions(trimmed, out var directFrom, out var directTo))
                        {
                            try
                            {
                                if (TryMove(directFrom, directTo))
                                    lastMessage = CompleteTurn(logger);
                            }
                            catch (ChessException ex)
                            {
                                lastMessage = "Ошибка: " + ex.Message;
                            }
                            continue;
                        }

                        lastMessage = "Неизвестная команда. Введите help.";
                    }

                    ClearScreen();
                    _board.Print();

                    if (_gameOver)
                    {
                        Console.WriteLine($"\nПартия завершена. Победитель: {_winner}");
                    }
                    else
                    {
                        Console.WriteLine("\nИгра остановлена пользователем.");
                        return;
                    }
                }

                Console.Write("Сыграть ещё раз? (y/n): ");
                string? answer = Console.ReadLine();
                if (!WantsReplay(answer)) break;

                _board = new Board();
                _wizards.Clear();
                _white = new Player(PieceColor.White);
                _black = new Player(PieceColor.Black);
                _current = _white;
                _gameOver = false;
                _winner = string.Empty;
                _promotionPending = false;
                _enPassantAvailable = false;
                _capturedStats.Clear();
                Setup();
            }
        }
    }
}