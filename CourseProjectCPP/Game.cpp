#include "Game.hpp"
#include "Pieces.hpp"
#include "Artifact.hpp"
#include "Exceptions.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace chess {

    namespace {

        void ClearScreen() {
#ifdef _WIN32
            std::system("cls");
#else
            std::system("clear");
#endif
        }

        bool ParsePosition(const std::string& token, Position& out) {
            if (token.size() < 2) return false;

            char colChar = static_cast<char>(
                std::tolower(static_cast<unsigned char>(token[0])));
            if (colChar < 'a' || colChar >= 'a' + BOARD_COLS) return false;

            int col = colChar - 'a';
            int row = 0;
            try {
                row = std::stoi(token.substr(1)) - 1;
            }
            catch (...) {
                return false;
            }
            if (row < 0 || row >= BOARD_ROWS) return false;

            out = Position{ row, col };
            return true;
        }

        bool ParseTwoPositions(const std::string& text, Position& from, Position& to) {
            std::string normalized = text;
            std::replace(normalized.begin(), normalized.end(), '-', ' ');

            std::istringstream in(normalized);
            std::string a, b;
            if (!(in >> a >> b)) return false;
            return ParsePosition(a, from) && ParsePosition(b, to);
        }

        bool WantsReplay(const std::string& answer) {
            if (answer.empty()) return false;
            char c = static_cast<char>(
                std::tolower(static_cast<unsigned char>(answer[0])));
            return c == 'y' || c == 'д';
        }

    } // namespace

    Game::Game()
        : m_white(PieceColor::White),
        m_black(PieceColor::Black),
        m_current(&m_white) {
    }

    void Game::Setup() {
        SetupPieces();
        SetupWizards();
    }

    void Game::SetupPieces() {
        auto place = [this](Player& player, PieceType type, Position pos) {
            auto piece = CreatePiece(type, player.GetColor(), pos);
            BasePiece* raw = piece.get();
            player.RegisterPiece(raw);
            m_board.PlacePiece(std::move(piece), pos);
            };

        const PieceType backRank[8] = {
            PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
            PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook
        };

        for (int i = 0; i < 8; ++i) {
            place(m_white, backRank[i], Position{ 0, i + 1 });
            place(m_white, PieceType::Pawn, Position{ 1, i + 1 });
            place(m_black, PieceType::Pawn, Position{ 6, i + 1 });
            place(m_black, backRank[i], Position{ 7, i + 1 });
        }
    }

    void Game::SetupWizards() {
        auto w1 = std::make_unique<Wizard>(0, Position{ 3, 0 }, +1);
        auto w2 = std::make_unique<Wizard>(1, Position{ 4, 9 }, -1);
        m_board.SetWizard({ 3, 0 }, w1.get());
        m_board.SetWizard({ 4, 9 }, w2.get());
        m_wizards.push_back(std::move(w1));
        m_wizards.push_back(std::move(w2));
    }

    void Game::DestroyPiece(Position p) {
        BasePiece* piece = m_board.GetPiece(p);
        if (!piece) return;
        Player& owner = (piece->GetColor() == PieceColor::White) ? m_white : m_black;
        owner.UnregisterPiece(piece);
        m_board.RemovePiece(p);
    }

    void Game::RemoveWizard(Wizard* w) {
        m_wizards.erase(
            std::remove_if(m_wizards.begin(), m_wizards.end(),
                [w](const std::unique_ptr<Wizard>& ptr) { return ptr.get() == w; }),
            m_wizards.end());
    }

    void Game::SpawnWizard(int row, int col, int dir) {
        if (row < 0 || row >= BOARD_ROWS) return;
        Position pos{ row, col };
        if (!m_board.InBounds(pos)) return;
        if (m_board.GetWizard(pos) != nullptr) return;

        if (m_board.GetPiece(pos) != nullptr) {
            DestroyPiece(pos);
        }
        if (m_board.GetArtifact(pos) != nullptr) {
            m_board.RemoveArtifact(pos);
        }

        auto wiz = std::make_unique<Wizard>(static_cast<int>(m_wizards.size()), pos, dir);
        Wizard* raw = wiz.get();
        m_wizards.push_back(std::move(wiz));
        m_board.SetWizard(pos, raw);
    }

    int Game::FindFreeColumn(int row, int preferredCol) const {
        if (row < 0 || row >= BOARD_ROWS) return -1;
        for (int offset = 0; offset < BOARD_COLS; ++offset) {
            int left = preferredCol - offset;
            if (left >= 0 && m_board.GetWizard({ row, left }) == nullptr) return left;
            if (offset != 0) {
                int right = preferredCol + offset;
                if (right < BOARD_COLS && m_board.GetWizard({ row, right }) == nullptr) return right;
            }
        }
        return -1;
    }

    void Game::SpawnWizardPair(int preferredCol) {
        int minRow = BOARD_ROWS;
        int maxRow = -1;

        for (const auto& w : m_wizards) {
            int r = w->GetPosition().row;
            if (r < minRow) minRow = r;
            if (r > maxRow) maxRow = r;
        }
        if (maxRow < 0) return;

        int newTopRow = minRow - 1;
        int newBottomRow = maxRow + 1;

        if (newTopRow >= 0) {
            int col = FindFreeColumn(newTopRow, preferredCol);
            if (col != -1) SpawnWizard(newTopRow, col, -1);
        }
        if (newBottomRow < BOARD_ROWS) {
            int col = FindFreeColumn(newBottomRow, preferredCol);
            if (col != -1) SpawnWizard(newBottomRow, col, +1);
        }
    }

    void Game::MoveWizard(Wizard* w) {
        Position old = w->GetPosition();
        int dir = w->GetDirection();
        int nextCol = old.col + dir;

        if (nextCol < 0 || nextCol >= BOARD_COLS) {
            dir = -dir;
            w->SetDirection(dir);
            nextCol = old.col + dir;
        }

        Position next{ old.row, nextCol };
        if (!m_board.InBounds(next)) return;
        if (m_board.GetWizard(next) != nullptr) return;

        BasePiece* piece = m_board.GetPiece(next);
        if (piece != nullptr) {
            if (piece->HasShield()) {
                piece->SetShield(false);
                return;
            }
            DestroyPiece(next);
        }

        Artifact* art = m_board.GetArtifact(next);
        bool boost = false;
        if (art != nullptr) {
            if (art->GetType() == ArtifactType::Boost) boost = true;
            m_board.RemoveArtifact(next);
        }

        m_board.SetWizard(old, nullptr);
        m_board.SetWizard(next, w);
        w->SetPosition(next);
        w->IncrementMoveCount();

        if (boost) {
            SpawnWizardPair(next.col);
        }

        if (w->GetMoveCount() % 2 == 1) {
            if (m_board.IsCompletelyFree(old)) {
                m_board.PlaceArtifact(CreateRandomArtifact(), old);
            }
        }
    }

    bool Game::IsSquareAttacked(Position pos, PieceColor byColor) const {
        for (int r = 0; r < BOARD_ROWS; ++r) {
            for (int c = 0; c < BOARD_COLS; ++c) {
                BasePiece* piece = m_board.GetPiece({ r, c });
                if (!piece || piece->GetColor() != byColor) continue;

                if (piece->GetType() == PieceType::Pawn) {
                    int dir = (byColor == PieceColor::White) ? 1 : -1;
                    for (int dc : {-1, 1}) {
                        if (piece->GetPosition().row + dir == pos.row &&
                            piece->GetPosition().col + dc == pos.col) {
                            return true;
                        }
                    }
                }
                else {
                    auto moves = piece->GetValidMoves(m_board);
                    if (std::find(moves.begin(), moves.end(), pos) != moves.end()) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    bool Game::IsKingInCheck(PieceColor color) const {
        for (int r = 0; r < BOARD_ROWS; ++r) {
            for (int c = 0; c < BOARD_COLS; ++c) {
                BasePiece* piece = m_board.GetPiece({ r, c });
                if (piece && piece->GetColor() == color &&
                    piece->GetType() == PieceType::King) {
                    PieceColor opposite = (color == PieceColor::White)
                        ? PieceColor::Black : PieceColor::White;
                    return IsSquareAttacked(piece->GetPosition(), opposite);
                }
            }
        }
        return true;
    }

    bool Game::IsMoveLegal(BasePiece* piece, Position from, Position to) {
        if (!piece) return false;

        auto moves = piece->GetValidMoves(m_board);
        if (std::find(moves.begin(), moves.end(), to) == moves.end()) return false;

        BasePiece* target = m_board.GetPiece(to);
        if (target && target->GetType() == PieceType::King) return false;

        Wizard* wiz = m_board.GetWizard(to);
        if (wiz && !piece->HasBoostActive()) return false;

        auto moving = m_board.RemovePiece(from);
        if (!moving) return false;

        Wizard* savedWizard = m_board.GetWizard(to);
        if (savedWizard) m_board.SetWizard(to, nullptr);

        auto captured = m_board.RemovePiece(to);
        m_board.PlacePiece(std::move(moving), to);

        bool inCheck = IsKingInCheck(piece->GetColor());

        auto back = m_board.RemovePiece(to);
        m_board.PlacePiece(std::move(back), from);
        if (captured) m_board.PlacePiece(std::move(captured), to);
        if (savedWizard) m_board.SetWizard(to, savedWizard);

        return !inCheck;
    }

    bool Game::HasAnyLegalMove(PieceColor color) {
        for (int r = 0; r < BOARD_ROWS; ++r) {
            for (int c = 0; c < BOARD_COLS; ++c) {
                BasePiece* piece = m_board.GetPiece({ r, c });
                if (!piece || piece->GetColor() != color) continue;
                auto moves = piece->GetValidMoves(m_board);
                for (const Position& to : moves) {
                    if (IsMoveLegal(piece, piece->GetPosition(), to)) return true;
                }
            }
        }
        return false;
    }

    void Game::CheckKings() {
        if (m_gameOver) return;

        bool whiteKing = false;
        bool blackKing = false;

        for (int r = 0; r < BOARD_ROWS; ++r) {
            for (int c = 0; c < BOARD_COLS; ++c) {
                BasePiece* p = m_board.GetPiece({ r, c });
                if (!p || p->GetType() != PieceType::King) continue;
                if (p->GetColor() == PieceColor::White) whiteKing = true;
                else blackKing = true;
            }
        }

        bool wizardsAlive = !m_wizards.empty();

        if (!whiteKing) {
            m_gameOver = true;
            m_winner = wizardsAlive ? "Волшебники" : "Чёрные";
        }
        else if (!blackKing) {
            m_gameOver = true;
            m_winner = wizardsAlive ? "Волшебники" : "Белые";
        }
    }

    void Game::CheckVictory() {
        CheckKings();
        if (m_gameOver) return;

        if (!HasAnyLegalMove(m_current->GetColor())) {
            m_gameOver = true;
            bool wizardsAlive = !m_wizards.empty();
            m_winner = wizardsAlive ? "Волшебники" : ToString(Opponent().GetColor());
        }
    }

    void Game::ProcessWizardTurn() {
        std::vector<Wizard*> current;
        for (auto& w : m_wizards) current.push_back(w.get());
        for (Wizard* w : current) {
            MoveWizard(w);
        }
    }

    void Game::NextTurn() {
        m_current = (m_current == &m_white) ? &m_black : &m_white;
    }

    bool Game::TryMove(Position from, Position to) {
        BasePiece* piece = m_board.GetPiece(from);
        if (!piece) throw InvalidMoveException("на исходной клетке нет фигуры");
        if (piece->GetColor() != m_current->GetColor())
            throw InvalidMoveException("это не ваша фигура");

        bool epAvailable = m_enPassantAvailable;
        Position epTarget = m_enPassantTarget;
        Position epPawnPos = m_enPassantPawnPos;
        m_enPassantAvailable = false;

        if (piece->GetType() == PieceType::King && std::abs(to.col - from.col) == 2) {
            if (!m_board.InBounds(to))
                throw InvalidMoveException("клетка за пределами доски");
            return TryCastle(from, to);
        }

        BasePiece* target = m_board.GetPiece(to);
        if (target && target->GetType() == PieceType::King)
            throw InvalidMoveException("короля взять нельзя");

        if (epAvailable && piece->GetType() == PieceType::Pawn &&
            to == epTarget && target == nullptr) {
            return TryEnPassant(from, to, epPawnPos);
        }

        auto moves = piece->GetValidMoves(m_board);
        if (std::find(moves.begin(), moves.end(), to) == moves.end())
            throw InvalidMoveException("фигура не может так пойти: путь занят или ход не по правилам");

        if (target && target->HasShield()) {
            if (IsKingInCheck(m_current->GetColor()))
                throw InvalidMoveException("нельзя атаковать: ваш король под шахом");
            target->SetShield(false);
            m_current->AddMana(Mana(target->GetManaCost()));
            return true;
        }

        Wizard* wiz = m_board.GetWizard(to);
        if (wiz && !piece->HasBoostActive())
            throw WizardCaptureException();

        if (!IsMoveLegal(piece, from, to))
            throw InvalidMoveException("после хода ваш король окажется под шахом");

        if (wiz) {
            m_board.SetWizard(to, nullptr);
            RemoveWizard(wiz);
            piece->SetBoostActive(false);
        }

        if (target) {
            int manaCost = target->GetManaCost();
            Player& opp = Opponent();
            opp.UnregisterPiece(target);
            auto captured = m_board.RemovePiece(to);
            m_current->AddMana(Mana(manaCost));
        }

        auto moving = m_board.RemovePiece(from);
        m_board.PlacePiece(std::move(moving), to);
        piece->SetHasMoved(true);

        Artifact* art = m_board.GetArtifact(to);
        if (art) {
            auto artifact = m_board.RemoveArtifact(to);
            m_current->AddArtifact(std::move(artifact));
        }

        if (piece->GetType() == PieceType::Pawn && std::abs(to.row - from.row) == 2) {
            m_enPassantAvailable = true;
            int dir = (piece->GetColor() == PieceColor::White) ? 1 : -1;
            m_enPassantTarget = Position{ from.row + dir, from.col };
            m_enPassantPawnPos = to;
        }

        if (piece->GetType() == PieceType::Pawn) {
            int lastRow = (piece->GetColor() == PieceColor::White) ? 7 : 0;
            if (to.row == lastRow) {
                m_promotionPending = true;
                m_promotionPos = to;
                m_promotionColor = piece->GetColor();
            }
        }

        return true;
    }

    bool Game::TryEnPassant(Position from, Position to, Position capturedPawnPos) {
        BasePiece* pawn = m_board.GetPiece(from);
        if (!pawn || pawn->GetType() != PieceType::Pawn) return false;
        if (pawn->GetColor() != m_current->GetColor()) return false;

        int dir = (pawn->GetColor() == PieceColor::White) ? 1 : -1;
        if (to.row != from.row + dir || std::abs(to.col - from.col) != 1)
            throw InvalidMoveException("взятие на проходе возможно только по диагонали на одну клетку");

        if (capturedPawnPos != Position{ from.row, to.col })
            throw InvalidMoveException("некорректное взятие на проходе");

        BasePiece* captured = m_board.GetPiece(capturedPawnPos);
        if (!captured || captured->GetType() != PieceType::Pawn)
            throw InvalidMoveException("нет пешки для взятия на проходе");
        if (captured->GetColor() == m_current->GetColor())
            throw InvalidMoveException("нельзя взять свою пешку");

        if (!m_board.IsFreeForPiece(to))
            throw InvalidMoveException("клетка для взятия на проходе занята");

        if (captured->HasShield()) {
            if (IsKingInCheck(m_current->GetColor()))
                throw InvalidMoveException("нельзя атаковать: ваш король под шахом");
            captured->SetShield(false);
            m_current->AddMana(Mana(captured->GetManaCost()));
            return true;
        }

        auto moving = m_board.RemovePiece(from);
        auto capturedPtr = m_board.RemovePiece(capturedPawnPos);
        m_board.PlacePiece(std::move(moving), to);
        bool inCheck = IsKingInCheck(m_current->GetColor());
        auto back = m_board.RemovePiece(to);
        m_board.PlacePiece(std::move(back), from);
        if (capturedPtr) m_board.PlacePiece(std::move(capturedPtr), capturedPawnPos);
        if (inCheck)
            throw InvalidMoveException("после взятия на проходе ваш король окажется под шахом");

        auto movingReal = m_board.RemovePiece(from);
        auto capturedReal = m_board.RemovePiece(capturedPawnPos);
        m_board.PlacePiece(std::move(movingReal), to);
        pawn = m_board.GetPiece(to);
        if (pawn) pawn->SetHasMoved(true);

        if (capturedReal) {
            int manaCost = capturedReal->GetManaCost();
            Player& opp = Opponent();
            opp.UnregisterPiece(capturedReal.get());
            m_current->AddMana(Mana(manaCost));
        }

        if (Artifact* art = m_board.GetArtifact(to)) {
            auto artifact = m_board.RemoveArtifact(to);
            m_current->AddArtifact(std::move(artifact));
        }

        return true;
    }

    void Game::HandlePromotion() {
        if (!m_promotionPending) return;

        std::cout << "Пешка достигла последней горизонтали. Превратить в (Q/R/B/N): ";
        std::string answer;
        std::getline(std::cin, answer);

        PieceType type = PieceType::Queen;
        if (!answer.empty()) {
            char c = static_cast<char>(
                std::toupper(static_cast<unsigned char>(answer[0])));
            if (c == 'R') type = PieceType::Rook;
            else if (c == 'B') type = PieceType::Bishop;
            else if (c == 'N') type = PieceType::Knight;
        }

        BasePiece* pawn = m_board.GetPiece(m_promotionPos);
        if (pawn) {
            Player& owner = (m_promotionColor == PieceColor::White) ? m_white : m_black;
            owner.UnregisterPiece(pawn);
            m_board.RemovePiece(m_promotionPos);

            auto newPiece = CreatePiece(type, m_promotionColor, m_promotionPos);
            BasePiece* raw = newPiece.get();
            owner.RegisterPiece(raw);
            m_board.PlacePiece(std::move(newPiece), m_promotionPos);
        }

        m_promotionPending = false;
    }

    bool Game::TryCastle(Position from, Position to) {
        BasePiece* king = m_board.GetPiece(from);
        if (!king || king->GetType() != PieceType::King)
            throw InvalidMoveException("рокировка возможна только королём");
        if (king->GetColor() != m_current->GetColor())
            throw InvalidMoveException("это не ваш король");
        if (king->HasMoved())
            throw InvalidMoveException("король уже двигался, рокировка невозможна");
        if (to.row != from.row)
            throw InvalidMoveException("рокировка выполняется по горизонтали");

        int direction = (to.col > from.col) ? 1 : -1;
        int rookCol = (direction > 0) ? from.col + 3 : from.col - 4;
        Position rookPos{ from.row, rookCol };

        BasePiece* rook = m_board.GetPiece(rookPos);
        if (!rook || rook->GetType() != PieceType::Rook ||
            rook->GetColor() != king->GetColor())
            throw InvalidMoveException("нет подходящей ладьи для рокировки");
        if (rook->HasMoved())
            throw InvalidMoveException("ладья уже двигалась, рокировка невозможна");

        for (int c = from.col + direction; c != rookCol; c += direction) {
            Position p{ from.row, c };
            if (!m_board.IsFreeForPiece(p))
                throw InvalidMoveException("между королём и ладьёй есть фигуры");
        }

        Position kingTo = to;
        Position rookTo{ from.row, to.col - direction };
        if (!m_board.IsFreeForPiece(kingTo))
            throw InvalidMoveException("клетка для короля при рокировке занята");
        if (!m_board.IsFreeForPiece(rookTo))
            throw InvalidMoveException("клетка для ладьи при рокировке занята");

        PieceColor enemy = (king->GetColor() == PieceColor::White)
            ? PieceColor::Black : PieceColor::White;
        if (IsSquareAttacked(from, enemy))
            throw InvalidMoveException("король под шахом, рокировка невозможна");
        int midCol = from.col + direction;
        if (IsSquareAttacked({ from.row, midCol }, enemy))
            throw InvalidMoveException("король проходит через атакованную клетку");
        if (IsSquareAttacked(to, enemy))
            throw InvalidMoveException("король окажется на атакованной клетке");

        auto movingKing = m_board.RemovePiece(from);
        auto movingRook = m_board.RemovePiece(rookPos);
        m_board.PlacePiece(std::move(movingKing), kingTo);
        m_board.PlacePiece(std::move(movingRook), rookTo);

        king = m_board.GetPiece(kingTo);
        rook = m_board.GetPiece(rookTo);
        if (king) king->SetHasMoved(true);
        if (rook) rook->SetHasMoved(true);

        if (Artifact* art = m_board.GetArtifact(kingTo)) {
            auto a = m_board.RemoveArtifact(kingTo);
            m_current->AddArtifact(std::move(a));
        }
        if (Artifact* art = m_board.GetArtifact(rookTo)) {
            auto a = m_board.RemoveArtifact(rookTo);
            m_current->AddArtifact(std::move(a));
        }

        return true;
    }

    bool Game::TryUseArtifact(int index, std::span<const Position> targets) {
        Player& player = *m_current;
        if (index < 0 || index >= static_cast<int>(player.GetInventory().size()))
            return false;

        Artifact* art = player.GetInventory()[index].get();

        if (art->GetType() == ArtifactType::Teleport) {
            if (targets.size() != 2) return false;
            BasePiece* piece = m_board.GetPiece(targets[0]);
            if (!piece) return false;
            if (!m_board.IsCompletelyFree(targets[1])) return false;

            auto moving = m_board.RemovePiece(targets[0]);
            m_board.PlacePiece(std::move(moving), targets[1]);
            bool inCheck = IsKingInCheck(player.GetColor());
            auto back = m_board.RemovePiece(targets[1]);
            m_board.PlacePiece(std::move(back), targets[0]);
            if (inCheck) return false;
        }
        else if (art->GetType() == ArtifactType::Exchange) {
            if (targets.size() != 2) return false;
            BasePiece* a = m_board.GetPiece(targets[0]);
            BasePiece* b = m_board.GetPiece(targets[1]);
            if (!a || !b) return false;
            if (a->GetColor() != player.GetColor() || b->GetColor() != player.GetColor()) return false;

            m_board.SwapPieces(a, b);
            bool inCheck = IsKingInCheck(player.GetColor());
            m_board.SwapPieces(a, b);
            if (inCheck) return false;
        }

        bool ok = player.UseArtifact(index, m_board, targets);
        if (ok && (art->GetType() == ArtifactType::Teleport || art->GetType() == ArtifactType::Exchange)) {
            m_enPassantAvailable = false;
        }
        return ok;
    }

    void Game::PrintStatus() const {
        std::cout << "Очередь: " << ToString(m_current->GetColor()) << "\n";

        auto printPlayer = [](const std::string& label, const Player& p) {
            std::cout << "  " << label << ": мана " << p.GetMana().Value()
                << ", артефактов: " << p.GetInventory().size() << "\n";
            const auto& inv = p.GetInventory();
            for (int i = 0; i < static_cast<int>(inv.size()); ++i) {
                std::cout << "    [" << i << "] " << inv[i]->GetName()
                    << " (" << inv[i]->GetCost() << " маны)\n";
            }

            std::vector<std::string> effects;
            for (BasePiece* piece : p.GetPieces()) {
                if (!piece) continue;
                std::string flags;
                if (piece->HasShield()) flags += " щит";
                if (piece->HasBoostActive()) flags += " усиление";
                if (!flags.empty()) {
                    effects.push_back(ToString(piece->GetType()) + " " +
                        ToString(piece->GetPosition()) + ":" + flags);
                }
            }
            if (!effects.empty()) {
                std::cout << "    Эффекты на фигурах:";
                for (const auto& e : effects) std::cout << " | " << e;
                std::cout << "\n";
            }
            };

        printPlayer("Белые", m_white);
        printPlayer("Чёрные", m_black);
        std::cout << "  Волшебников на доске: " << m_wizards.size() << "\n";
    }

    std::string Game::HelpText() const {
        std::ostringstream out;
        out << "Команды:\n"
            << "  e4 d5 / e4-d5 / move e4 d5  - ход фигурой: откуда и куда (столбцы a..j, строки 1..8)\n"
            << "  f1 h1 / f1 d1               - рокировка: король на 2 клетки по горизонтали\n"
            << "  use idx e4                  - применить Щит или Усиление на фигуру в e4\n"
            << "  use idx e4 d5               - применить Обмен или Телепорт (две клетки)\n"
            << "  use idx                     - применить Источник\n"
            << "  idx - номер артефакта в инвентаре игрока, начиная с 0.\n"
            << "  Список артефактов с номерами выводит команда status: строки [0], [1], ...\n"
            << "  status                      - очередь, мана, инвентарь и эффекты на фигурах\n"
            << "  board                       - перерисовать доску\n"
            << "  help                        - эта справка\n"
            << "  quit                        - выход из игры\n"
            << "\n"
            << "После хода фигурой, Телепорта или Обмена волшебники сдвигаются сами,\n"
            << "очередь переходит сопернику. Щит, Усиление и Источник очередь не завершают.\n"
            << "\n"
            << "Обозначения на доске:\n"
            << "  Белые фигуры: P - пешка, N - конь, B - слон, R - ладья, Q - ферзь, K - король\n"
            << "  Чёрные фигуры: p - пешка, n - конь, b - слон, r - ладья, q - ферзь, k - король\n"
            << "  W - волшебник\n"
            << "  Артефакты: S - Щит, E - Обмен, U - Усиление, O - Источник, T - Телепорт\n"
            << "  . - пустая клетка\n"
            << "\n"
            << "Эффекты на фигурах (щит, усиление) показаны в статусе.\n";
        return out.str();
    }

    void Game::Run() {
        while (true) {
            std::string lastMessage = "Шахматы с волшебниками. Введите help для справки.";

            while (!m_gameOver) {
                CheckVictory();
                if (m_gameOver) break;

                ClearScreen();
                m_board.Print();
                PrintStatus();
                if (!lastMessage.empty()) {
                    std::cout << lastMessage << "\n";
                    lastMessage.clear();
                }

                std::cout << "> ";
                std::string line;
                if (!std::getline(std::cin, line)) return;
                if (line.empty()) continue;

                std::istringstream in(line);
                std::string cmd;
                in >> cmd;

                if (cmd == "quit") {
                    lastMessage = "Выход из игры.";
                    break;
                }

                if (cmd == "help") {
                    lastMessage = HelpText();
                    continue;
                }

                if (cmd == "board") {
                    lastMessage = "Доска обновлена.";
                    continue;
                }

                if (cmd == "status") {
                    lastMessage = "Статус обновлён.";
                    continue;
                }

                if (cmd == "end") {
                    lastMessage = "Команда end не нужна: ход завершается сам после хода фигурой, Телепорта или Обмена.";
                    continue;
                }

                if (cmd == "move") {
                    std::string rest;
                    std::getline(in, rest);
                    Position from{}, to{};
                    if (!ParseTwoPositions(rest, from, to)) {
                        lastMessage = "Формат: move e4 d5 или move e4-d5";
                        continue;
                    }
                    try {
                        if (TryMove(from, to)) {
                            HandlePromotion();
                            bool hadWizards = !m_wizards.empty();
                            if (hadWizards) ProcessWizardTurn();
                            CheckKings();
                            if (!m_gameOver) {
                                NextTurn();
                                if (m_wizards.empty()) {
                                    lastMessage = "Сделано. Волшебники побеждены! Очередь: " +
                                        ToString(m_current->GetColor());
                                }
                                else {
                                    lastMessage = "Сделано. Волшебники сходили. Очередь: " +
                                        ToString(m_current->GetColor());
                                }
                            }
                            else {
                                lastMessage = "Сделано. Партия завершена.";
                            }
                        }
                    }
                    catch (const ChessException& e) {
                        lastMessage = std::string("Ошибка: ") + e.what();
                    }
                    continue;
                }

                if (cmd == "use") {
                    int idx;
                    if (!(in >> idx)) {
                        lastMessage = "Формат: use idx [a1] [b2]";
                        continue;
                    }
                    Player& player = *m_current;
                    if (idx < 0 || idx >= static_cast<int>(player.GetInventory().size())) {
                        lastMessage = "Нет артефакта с таким индексом.";
                        continue;
                    }

                    Artifact* art = player.GetInventory()[idx].get();
                    std::vector<Position> targets;
                    std::string token;

                    if (art->GetType() == ArtifactType::Shield || art->GetType() == ArtifactType::Boost) {
                        if (!(in >> token)) {
                            lastMessage = "Нужна клетка фигуры: use idx e4";
                            continue;
                        }
                        Position p{};
                        if (!ParsePosition(token, p)) {
                            lastMessage = "Неверная клетка. Пример: e4";
                            continue;
                        }
                        targets.push_back(p);
                    }
                    else if (art->GetType() == ArtifactType::Exchange ||
                        art->GetType() == ArtifactType::Teleport) {
                        std::string t1, t2;
                        if (!(in >> t1 >> t2)) {
                            lastMessage = "Нужны две клетки: use idx e4 d5";
                            continue;
                        }
                        Position p1{}, p2{};
                        if (!ParsePosition(t1, p1) || !ParsePosition(t2, p2)) {
                            lastMessage = "Неверные клетки. Пример: e4 d5";
                            continue;
                        }
                        targets.push_back(p1);
                        targets.push_back(p2);
                    }

                    ArtifactType type = art->GetType();
                    bool ok = TryUseArtifact(idx, targets);
                    if (ok) {
                        bool endsTurn = (type == ArtifactType::Teleport || type == ArtifactType::Exchange);
                        if (endsTurn) {
                            HandlePromotion();
                            bool hadWizards = !m_wizards.empty();
                            if (hadWizards) ProcessWizardTurn();
                            CheckKings();
                            if (!m_gameOver) {
                                NextTurn();
                                if (m_wizards.empty()) {
                                    lastMessage = "Сделано. Волшебники побеждены! Очередь: " +
                                        ToString(m_current->GetColor());
                                }
                                else {
                                    lastMessage = "Сделано. Волшебники сходили. Очередь: " +
                                        ToString(m_current->GetColor());
                                }
                            }
                            else {
                                lastMessage = "Сделано. Партия завершена.";
                            }
                        }
                        else {
                            lastMessage = "Артефакт применён. Можно сделать ход.";
                        }
                    }
                    else {
                        lastMessage = "Не удалось применить артефакт.";
                    }
                    continue;
                }

                Position from{}, to{};
                if (ParseTwoPositions(line, from, to)) {
                    try {
                        if (TryMove(from, to)) {
                            HandlePromotion();
                            bool hadWizards = !m_wizards.empty();
                            if (hadWizards) ProcessWizardTurn();
                            CheckKings();
                            if (!m_gameOver) {
                                NextTurn();
                                if (m_wizards.empty()) {
                                    lastMessage = "Сделано. Волшебники побеждены! Очередь: " +
                                        ToString(m_current->GetColor());
                                }
                                else {
                                    lastMessage = "Сделано. Волшебники сходили. Очередь: " +
                                        ToString(m_current->GetColor());
                                }
                            }
                            else {
                                lastMessage = "Сделано. Партия завершена.";
                            }
                        }
                    }
                    catch (const ChessException& e) {
                        lastMessage = std::string("Ошибка: ") + e.what();
                    }
                    continue;
                }

                lastMessage = "Неизвестная команда. Введите help.";
            }

            ClearScreen();
            m_board.Print();

            if (m_gameOver) {
                std::cout << "\nПартия завершена. Победитель: " << m_winner << "\n";
                std::cout << "Сыграть ещё раз? (y/n): ";
                std::string answer;
                if (!std::getline(std::cin, answer)) break;
                if (!WantsReplay(answer)) break;

                m_board = Board();
                m_wizards.clear();
                m_white = Player(PieceColor::White);
                m_black = Player(PieceColor::Black);
                m_current = &m_white;
                m_gameOver = false;
                m_winner.clear();
                m_promotionPending = false;
                m_enPassantAvailable = false;
                Setup();
            }
            else {
                std::cout << "\nИгра остановлена пользователем.\n";
                break;
            }
        }
    }

} // namespace chess