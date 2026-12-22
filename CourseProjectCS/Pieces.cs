using System;
using System.Collections.Generic;
using System.Linq;

namespace Chess
{
    public abstract class BasePiece : IComparable<BasePiece>, IEquatable<BasePiece>
    {
        private static int _createdCount = 0;
        public static int CreatedCount => _createdCount;

        public PieceColor Color { get; }
        public PieceType Type { get; }
        public Position Position { get; private set; }
        public int ManaCost { get; }
        public bool HasShield { get; private set; }
        public bool HasMoved { get; private set; }
        public bool HasBoostActive { get; private set; }

        public string TypeName => BoardConstants.PieceTypeToString(Type);

        protected BasePiece(PieceColor color, PieceType type, Position pos, int manaCost)
        {
            _createdCount++;
            Color = color;
            Type = type;
            Position = pos;
            ManaCost = manaCost;
        }

        protected BasePiece(BasePiece other)
        {
            _createdCount++;
            Color = other.Color;
            Type = other.Type;
            Position = other.Position;
            ManaCost = other.ManaCost;
            HasShield = other.HasShield;
            HasMoved = other.HasMoved;
            HasBoostActive = other.HasBoostActive;
        }

        // Раннее связывание: невиртуальный метод, в наследниках скрыт через new
        public string GetKind() => "Базовая фигура";

        // Позднее связывание: виртуальный метод
        public virtual string Describe()
        {
            string s = $"{TypeName} {BoardConstants.ColorToString(Color)} в {Position.ToNotation()}";
            if (HasShield) s += " [щит]";
            if (HasBoostActive) s += " [усиление]";
            return s;
        }

        public abstract List<Position> GetValidMoves(Board board);
        public abstract BasePiece Clone();
        public abstract char Symbol { get; }

        public void SetPosition(Position pos) => Position = pos;
        public void SetHasMoved(bool value) => HasMoved = value;
        public void SetShield(bool value) => HasShield = value;
        public void SetBoostActive(bool value) => HasBoostActive = value;

        public int CompareTo(BasePiece? other) =>
            string.Compare(TypeName, other?.TypeName, StringComparison.CurrentCulture);

        public bool Equals(BasePiece? other) =>
            other != null && Color == other.Color && Type == other.Type && Position == other.Position;

        public override bool Equals(object? obj) => obj is BasePiece other && Equals(other);

        public override int GetHashCode() => HashCode.Combine(Color, Type, Position);

        public override string ToString() => Describe();

        protected static bool CanLandEmpty(Board board, Position p) =>
            board.InBounds(p) && board.GetPiece(p) == null && board.GetWizard(p) == null;

        protected static bool CanCapture(Board board, Position p, PieceColor color, bool boost)
        {
            if (!board.InBounds(p)) return false;
            BasePiece? piece = board.GetPiece(p);
            if (piece != null) return piece.Color != color;
            if (board.GetWizard(p) != null) return boost;
            return false;
        }

        protected static bool CanStepOrCapture(Board board, Position p, PieceColor color, bool boost)
        {
            if (!board.InBounds(p)) return false;
            BasePiece? piece = board.GetPiece(p);
            if (piece != null) return piece.Color != color;
            if (board.GetWizard(p) != null) return boost;
            return true;
        }

        protected static List<Position> SlidingMoves(
            Board board, Position from, PieceColor color, bool boost,
            IReadOnlyList<(int dr, int dc)> dirs)
        {
            var moves = new List<Position>();
            foreach (var (dr, dc) in dirs)
            {
                int r = from.Row + dr;
                int c = from.Col + dc;
                while (board.InBounds(new Position(r, c)))
                {
                    var p = new Position(r, c);
                    BasePiece? piece = board.GetPiece(p);
                    if (piece != null)
                    {
                        if (piece.Color != color) moves.Add(p);
                        break;
                    }
                    if (board.GetWizard(p) != null)
                    {
                        if (boost) moves.Add(p);
                        break;
                    }
                    moves.Add(p);
                    r += dr;
                    c += dc;
                }
            }
            return moves;
        }
    }

    public sealed class Pawn : BasePiece, IShieldable
    {
        public Pawn(PieceColor color, Position pos) : base(color, PieceType.Pawn, pos, 1) { }
        public Pawn(Pawn other) : base(other) { }

        public new string GetKind() => "Пешка";

        public void ActivateShield() => SetShield(true);
        public bool IsShieldActive => HasShield;
        public void BreakShield() => SetShield(false);

        public override string Describe() =>
            base.Describe() + " (идёт на 1 вперёд)";

        public override List<Position> GetValidMoves(Board board)
        {
            var moves = new List<Position>();
            int dir = Color == PieceColor.White ? 1 : -1;
            int startRow = Color == PieceColor.White ? 1 : 6;

            var one = new Position(Position.Row + dir, Position.Col);
            if (CanLandEmpty(board, one))
            {
                moves.Add(one);
                if (Position.Row == startRow)
                {
                    var two = new Position(Position.Row + 2 * dir, Position.Col);
                    if (CanLandEmpty(board, two)) moves.Add(two);
                }
            }

            foreach (int dc in new[] { -1, 1 })
            {
                var diag = new Position(Position.Row + dir, Position.Col + dc);
                if (CanCapture(board, diag, Color, HasBoostActive)) moves.Add(diag);
            }
            return moves;
        }

        public override BasePiece Clone() => new Pawn(this);
        public override char Symbol => Color == PieceColor.White ? 'P' : 'p';
    }

    public sealed class Knight : BasePiece, IShieldable
    {
        public Knight(PieceColor color, Position pos) : base(color, PieceType.Knight, pos, 3) { }
        public Knight(Knight other) : base(other) { }

        public new string GetKind() => "Конь";

        public void ActivateShield() => SetShield(true);
        public bool IsShieldActive => HasShield;
        public void BreakShield() => SetShield(false);

        public override string Describe() =>
            $"Могучий Конь цвета {BoardConstants.ColorToString(Color)} (ходит буквой Г)";

        public override List<Position> GetValidMoves(Board board)
        {
            var offsets = new (int dr, int dc)[]
            {
                (2, 1), (2, -1), (-2, 1), (-2, -1),
                (1, 2), (1, -2), (-1, 2), (-1, -2)
            };

            return offsets
                .Select(o => new Position(Position.Row + o.dr, Position.Col + o.dc))
                .Where(p => CanStepOrCapture(board, p, Color, HasBoostActive))
                .ToList();
        }

        public override BasePiece Clone() => new Knight(this);
        public override char Symbol => Color == PieceColor.White ? 'N' : 'n';
    }

    public sealed class Bishop : BasePiece, IShieldable
    {
        public Bishop(PieceColor color, Position pos) : base(color, PieceType.Bishop, pos, 3) { }
        public Bishop(Bishop other) : base(other) { }

        public new string GetKind() => "Слон";

        public void ActivateShield() => SetShield(true);
        public bool IsShieldActive => HasShield;
        public void BreakShield() => SetShield(false);

        public override string Describe() =>
            base.Describe() + " (ходит по диагонали)";

        public override List<Position> GetValidMoves(Board board)
        {
            var dirs = new (int dr, int dc)[]
            {
                (1, 1), (1, -1), (-1, 1), (-1, -1)
            };
            return SlidingMoves(board, Position, Color, HasBoostActive, dirs);
        }

        public override BasePiece Clone() => new Bishop(this);
        public override char Symbol => Color == PieceColor.White ? 'B' : 'b';
    }

    public sealed class Rook : BasePiece, IShieldable
    {
        public Rook(PieceColor color, Position pos) : base(color, PieceType.Rook, pos, 5) { }
        public Rook(Rook other) : base(other) { }

        public new string GetKind() => "Ладья";

        public void ActivateShield() => SetShield(true);
        public bool IsShieldActive => HasShield;
        public void BreakShield() => SetShield(false);

        public override string Describe() =>
            base.Describe() + " (ходит по вертикали и горизонтали)";

        public override List<Position> GetValidMoves(Board board)
        {
            var dirs = new (int dr, int dc)[]
            {
                (1, 0), (-1, 0), (0, 1), (0, -1)
            };
            return SlidingMoves(board, Position, Color, HasBoostActive, dirs);
        }

        public override BasePiece Clone() => new Rook(this);
        public override char Symbol => Color == PieceColor.White ? 'R' : 'r';
    }

    public sealed class Queen : BasePiece, IShieldable
    {
        public Queen(PieceColor color, Position pos) : base(color, PieceType.Queen, pos, 9) { }
        public Queen(Queen other) : base(other) { }

        public new string GetKind() => "Ферзь";

        public void ActivateShield() => SetShield(true);
        public bool IsShieldActive => HasShield;
        public void BreakShield() => SetShield(false);

        public override string Describe() =>
            base.Describe() + " (самая сильная фигура)";

        public override List<Position> GetValidMoves(Board board)
        {
            var dirs = new (int dr, int dc)[]
            {
                (1, 0), (-1, 0), (0, 1), (0, -1),
                (1, 1), (1, -1), (-1, 1), (-1, -1)
            };
            return SlidingMoves(board, Position, Color, HasBoostActive, dirs);
        }

        public override BasePiece Clone() => new Queen(this);
        public override char Symbol => Color == PieceColor.White ? 'Q' : 'q';
    }

    public sealed class King : BasePiece
    {
        public King(PieceColor color, Position pos) : base(color, PieceType.King, pos, 0) { }
        public King(King other) : base(other) { }

        public new string GetKind() => "Король";

        public override string Describe() =>
            base.Describe() + " (главная фигура)";

        public override List<Position> GetValidMoves(Board board)
        {
            var moves = new List<Position>();
            for (int dr = -1; dr <= 1; ++dr)
            {
                for (int dc = -1; dc <= 1; ++dc)
                {
                    if (dr == 0 && dc == 0) continue;
                    var p = new Position(Position.Row + dr, Position.Col + dc);
                    if (CanStepOrCapture(board, p, Color, HasBoostActive))
                        moves.Add(p);
                }
            }
            return moves;
        }

        public override BasePiece Clone() => new King(this);
        public override char Symbol => Color == PieceColor.White ? 'K' : 'k';
    }

    public class Wizard
    {
        public int Id { get; }
        public Position Position { get; set; }
        public int Direction { get; set; }
        public int MoveCount { get; private set; }

        public Wizard(int id, Position pos, int dir)
        {
            Id = id;
            Position = pos;
            Direction = dir;
        }

        public void IncrementMoveCount() => MoveCount++;
    }
}