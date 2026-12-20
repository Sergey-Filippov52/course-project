#include "Game.hpp"
#include "Pieces.hpp"
#include "Artifact.hpp"
#include "Exceptions.hpp"

#include <algorithm>
#include <array>
#include <cctype>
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
            SpawnWizard(old.row - 1, next.col, -1);
            SpawnWizard(old.row + 1, next.col, +1);
        }

        if (w->GetMoveCount() % 2 == 1) {
            if (m_board.IsCompletelyFree(old)) {
                m_board.PlaceArtifact(CreateRandomArtifact(), old);
            }
        }
    }

    bool Game::IsSquareAttacked(Position pos, PieceColor byColor) const {
        const Player& player = (byColor == PieceColor::White) ? m_white : m_black;
        for (BasePiece* piece : player.GetPieces()) {
            if (!piece) continue;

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
        return false;
    }

    bool Game::IsKingInCheck(PieceColor color) const {
        const Player& player = (color == PieceColor::White) ? m_white : m_black;
        for (BasePiece* piece : player.GetPieces()) {
            if (piece && piece->GetType() == PieceType::King) {
                PieceColor opposite = (color == PieceColor::White) ? PieceColor::Black : PieceColor::White;
                return IsSquareAttacked(piece->GetPosition(), opposite);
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
        Player& player = (color == PieceColor::White) ? m_white : m_black;
        for (BasePiece* piece : player.GetPieces()) {
            if (!piece) continue;
            auto moves = piece->GetValidMoves(m_board);
            for (const Position& to : moves) {
                if (IsMoveLegal(piece, piece->GetPosition(), to)) return true;
            }
        }
        return false;
    }

    void Game::CheckKings() {
        if (m_gameOver) return;

        bool whiteKing = false;
        bool blackKing = false;

        for (BasePiece* p : m_white.GetPieces()) {
            if (p && p->GetType() == PieceType::King) whiteKing = true;
        }
        for (BasePiece* p : m_black.GetPieces()) {
            if (p && p->GetType() == PieceType::King) blackKing = true;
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

        BasePiece* target = m_board.GetPiece(to);
        if (target && target->GetType() == PieceType::King)
            throw InvalidMoveException("короля взять нельзя");

        auto moves = piece->GetValidMoves(m_board);
        if (std::find(moves.begin(), moves.end(), to) == moves.end())
            throw InvalidMoveException("фигура не может так пойти: путь занят или ход не по правилам");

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

        if (piece->GetType() == PieceType::Pawn) {
            int lastRow = (piece->GetColor() == PieceColor::White) ? 7 : 0;
            if (to.row == lastRow) {
                PieceColor color = piece->GetColor();
                m_current->UnregisterPiece(piece);
                m_board.RemovePiece(to);
                auto queen = std::make_unique<Queen>(color, to);
                BasePiece* raw = queen.get();
                m_current->RegisterPiece(raw);
                m_board.PlacePiece(std::move(queen), to);
            }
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

        return player.UseArtifact(index, m_board, targets);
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
            << "  e4 d5 (или e4-d5, move e4 d5) - ход фигурой (столбцы a..j, строки 1..8)\n"
            << "  use idx e4      - Щит или Усиление на фигуру в e4\n"
            << "  use idx e4 d5   - Обмен или Телепорт (две клетки)\n"
            << "  use idx         - Источник\n"
            << "  status, board, help, quit\n"
            << "После хода фигурой, Телепорта или Обмена волшебники сдвигаются сами,\n"
            << "очередь переходит сопернику. Щит, Усиление и Источник очередь не завершают.\n"
            << "Обозначения на доске:\n"
            << "  Белые: P N B R Q K; Чёрные: p n b r q k; W - волшебник\n"
            << "  Артефакты: S-Щит, E-Обмен, U-Усиление, O-Источник, T-Телепорт\n"
            << "Эффекты на фигурах (усиление, щит) показаны в статусе, а не на доске.\n";
        return out.str();
    }

    void Game::Run() {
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
            if (!std::getline(std::cin, line)) break;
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
                        ProcessWizardTurn();
                        CheckKings();
                        if (!m_gameOver) {
                            NextTurn();
                            lastMessage = "Сделано. Волшебники сходили. Очередь: " +
                                ToString(m_current->GetColor());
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
                        ProcessWizardTurn();
                        CheckKings();
                        if (!m_gameOver) {
                            NextTurn();
                            lastMessage = "Сделано. Волшебники сходили. Очередь: " +
                                ToString(m_current->GetColor());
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
                        ProcessWizardTurn();
                        CheckKings();
                        if (!m_gameOver) {
                            NextTurn();
                            lastMessage = "Сделано. Волшебники сходили. Очередь: " +
                                ToString(m_current->GetColor());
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
        }
        else {
            std::cout << "\nИгра остановлена пользователем.\n";
        }
    }

} // namespace chess