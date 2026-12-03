#include "Bishop.hpp"

namespace chess {
    Bishop::Bishop(std::string_view color, int row, int col)
        : BasePiece("Слон", color, row, col) {
        std::cout << "[Bishop] Constructed\n";
    }

    Bishop::~Bishop() {
        std::cout << "[Bishop] Destroyed\n";
    }

    std::string Bishop::GetMovePattern() const {
        return "по диагонали";
    }

    std::string Bishop::Describe() const {
        return BasePiece::Describe() + " | Особенность: ходит только по своему цвету";
    }

    std::unique_ptr<BasePiece> Bishop::Clone() const {
        return std::make_unique<Bishop>(*this);
    }

    void Bishop::ActivateShield() {
        m_hasShield = true;
        std::cout << "[Слон] Активирован щит!\n";
    }

    bool Bishop::IsShieldActive() const {
        return m_hasShield;
    }
}