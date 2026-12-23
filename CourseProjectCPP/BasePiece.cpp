#include "BasePiece.hpp"
#include <utility>

namespace chess {

    BasePiece::BasePiece(PieceColor color, PieceType type, Position pos, int manaCost)
        : m_meta(std::make_shared<PieceMeta>()),
        m_color(color),
        m_type(type),
        m_pos(pos),
        m_manaCost(manaCost) {
        m_meta->flavorText = "‘игура: " + ToString(type);
    }

    BasePiece::BasePiece(const BasePiece& other)
        : m_meta(std::make_shared<PieceMeta>(*other.m_meta)),
        m_color(other.m_color),
        m_type(other.m_type),
        m_pos(other.m_pos),
        m_manaCost(other.m_manaCost),
        m_hasShield(other.m_hasShield),
        m_hasMoved(other.m_hasMoved) {
    }

    BasePiece::BasePiece(BasePiece&& other) noexcept
        : m_meta(std::move(other.m_meta)),
        m_color(other.m_color),
        m_type(other.m_type),
        m_pos(other.m_pos),
        m_manaCost(other.m_manaCost),
        m_hasShield(other.m_hasShield),
        m_hasMoved(other.m_hasMoved) {
    }

    BasePiece& BasePiece::operator=(const BasePiece& other) {
        if (this == &other) return *this;
        m_meta = std::make_shared<PieceMeta>(*other.m_meta);
        m_color = other.m_color;
        m_type = other.m_type;
        m_pos = other.m_pos;
        m_manaCost = other.m_manaCost;
        m_hasShield = other.m_hasShield;
        m_hasMoved = other.m_hasMoved;
        return *this;
    }

    BasePiece& BasePiece::operator=(BasePiece&& other) noexcept {
        if (this == &other) return *this;
        m_meta = std::move(other.m_meta);
        m_color = other.m_color;
        m_type = other.m_type;
        m_pos = other.m_pos;
        m_manaCost = other.m_manaCost;
        m_hasShield = other.m_hasShield;
        m_hasMoved = other.m_hasMoved;
        return *this;
    }

    BasePiece::~BasePiece() = default;

    std::string BasePiece::Describe() const {
        return ToString(m_type) + " " + ToString(m_color) + " в " + ToString(m_pos);
    }

} // namespace chess