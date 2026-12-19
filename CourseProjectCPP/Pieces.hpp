#pragma once
#include "BasePiece.hpp"

namespace chess {

    class Pawn final : public BasePiece, public IShieldable {
    public:
        Pawn(PieceColor color, Position pos);
        void ActivateShield() override { m_hasShield = true; }
        bool IsShieldActive() const override { return m_hasShield; }
        void BreakShield() override { m_hasShield = false; }
        std::string GetKind() const { return "Пешка"; }
        std::string Describe() const override;
        std::vector<Position> GetValidMoves(const Board& board) const override;
        std::unique_ptr<BasePiece> Clone() const override;
        char GetSymbol() const override;
    };

    class Knight final : public BasePiece, public IShieldable {
    public:
        Knight(PieceColor color, Position pos);
        void ActivateShield() override { m_hasShield = true; }
        bool IsShieldActive() const override { return m_hasShield; }
        void BreakShield() override { m_hasShield = false; }
        std::string GetKind() const { return "Конь"; }
        std::string Describe() const override;
        std::vector<Position> GetValidMoves(const Board& board) const override;
        std::unique_ptr<BasePiece> Clone() const override;
        char GetSymbol() const override;
    };

    class Bishop final : public BasePiece, public IShieldable {
    public:
        Bishop(PieceColor color, Position pos);
        void ActivateShield() override { m_hasShield = true; }
        bool IsShieldActive() const override { return m_hasShield; }
        void BreakShield() override { m_hasShield = false; }
        std::string GetKind() const { return "Слон"; }
        std::string Describe() const override;
        std::vector<Position> GetValidMoves(const Board& board) const override;
        std::unique_ptr<BasePiece> Clone() const override;
        char GetSymbol() const override;
    };

    class Rook final : public BasePiece, public IShieldable {
    public:
        Rook(PieceColor color, Position pos);
        void ActivateShield() override { m_hasShield = true; }
        bool IsShieldActive() const override { return m_hasShield; }
        void BreakShield() override { m_hasShield = false; }
        std::string GetKind() const { return "Ладья"; }
        std::string Describe() const override;
        std::vector<Position> GetValidMoves(const Board& board) const override;
        std::unique_ptr<BasePiece> Clone() const override;
        char GetSymbol() const override;
    };

    class Queen final : public BasePiece, public IShieldable {
    public:
        Queen(PieceColor color, Position pos);
        void ActivateShield() override { m_hasShield = true; }
        bool IsShieldActive() const override { return m_hasShield; }
        void BreakShield() override { m_hasShield = false; }
        std::string GetKind() const { return "Ферзь"; }
        std::string Describe() const override;
        std::vector<Position> GetValidMoves(const Board& board) const override;
        std::unique_ptr<BasePiece> Clone() const override;
        char GetSymbol() const override;
    };

    class King final : public BasePiece {
    public:
        King(PieceColor color, Position pos);
        std::string GetKind() const { return "Король"; }
        std::string Describe() const override;
        std::vector<Position> GetValidMoves(const Board& board) const override;
        std::unique_ptr<BasePiece> Clone() const override;
        char GetSymbol() const override;
    };

    std::unique_ptr<BasePiece> CreatePiece(PieceType type, PieceColor color, Position pos);

} // namespace chess