#pragma once
#include "Types.hpp"
#include <iosfwd>
#include <memory>
#include <string>
#include <vector>

namespace chess {

    class Board;

    class IShieldable {
    public:
        virtual ~IShieldable() = default;
        virtual void ActivateShield() = 0;
        virtual bool IsShieldActive() const = 0;
        virtual void BreakShield() = 0;
    };

    struct PieceMeta {
        std::string flavorText;
    };

    class BasePiece {
    protected:
        std::shared_ptr<PieceMeta> m_meta;
        PieceColor m_color;
        PieceType m_type;
        Position m_pos;
        int m_manaCost;
        bool m_hasShield = false;
        bool m_hasMoved = false;

    public:
        BasePiece(PieceColor color, PieceType type, Position pos, int manaCost);
        BasePiece(const BasePiece& other);
        BasePiece(BasePiece&& other) noexcept;
        BasePiece& operator=(const BasePiece& other);
        BasePiece& operator=(BasePiece&& other) noexcept;
        virtual ~BasePiece();

        std::string GetKind() const { return "Базовая фигура"; }

        virtual std::string Describe() const;
        virtual std::vector<Position> GetValidMoves(const Board& board) const = 0;
        virtual std::unique_ptr<BasePiece> Clone() const = 0;
        virtual char GetSymbol() const = 0;

        PieceColor GetColor() const { return m_color; }
        PieceType GetType() const { return m_type; }
        Position GetPosition() const { return m_pos; }
        int GetManaCost() const { return m_manaCost; }
        bool HasMoved() const { return m_hasMoved; }
        bool HasShield() const { return m_hasShield; }

        void SetPosition(Position pos) { m_pos = pos; }
        void SetHasMoved(bool v) { m_hasMoved = v; }
        void SetShield(bool v) { m_hasShield = v; }

        friend std::ostream& operator<<(std::ostream& out, const BasePiece& p) {
            return out << p.Describe();
        }
    };

} // namespace chess