#pragma once
#include "Board.hpp"
#include "Player.hpp"
#include "Wizard.hpp"
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace chess {

    class Game {
    private:
        Board m_board;
        Player m_white;
        Player m_black;
        Player* m_current;
        std::vector<std::unique_ptr<Wizard>> m_wizards;
        bool m_gameOver = false;
        std::string m_winner;

        bool m_promotionPending = false;
        Position m_promotionPos{};
        PieceColor m_promotionColor = PieceColor::White;

        bool m_enPassantAvailable = false;
        Position m_enPassantTarget{};
        Position m_enPassantPawnPos{};

        void SetupPieces();
        void SetupWizards();
        void DestroyPiece(Position p);
        void RemoveWizard(Wizard* w);
        void SpawnWizard(int row, int col, int dir);
        int FindFreeColumn(int row, int preferredCol) const;
        void SpawnWizardPair(int preferredCol);
        void MoveWizard(Wizard* w);

        bool IsSquareAttacked(Position pos, PieceColor byColor) const;
        bool IsKingInCheck(PieceColor color) const;
        bool IsMoveLegal(BasePiece* piece, Position from, Position to);
        bool HasAnyLegalMove(PieceColor color);
        void CheckKings();
        void CheckVictory();
        void ProcessWizardTurn();
        void NextTurn();

        bool TryMove(Position from, Position to);
        bool TryCastle(Position from, Position to);
        bool TryEnPassant(Position from, Position to, Position capturedPawnPos);
        bool TryUseArtifact(int index, std::span<const Position> targets);
        void HandlePromotion();

    public:
        Game();

        void Setup();
        void Run();

        Board& GetBoard() { return m_board; }
        Player& CurrentPlayer() { return *m_current; }
        Player& Opponent() { return (m_current == &m_white) ? m_black : m_white; }
        bool IsGameOver() const { return m_gameOver; }
        const std::string& Winner() const { return m_winner; }

        void PrintStatus() const;
        std::string HelpText() const;
    };

} // namespace chess