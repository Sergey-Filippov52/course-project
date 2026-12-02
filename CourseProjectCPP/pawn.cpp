#include "Pawn.hpp"

namespace chess {

    Pawn::Pawn(std::string_view color, int row, int col)
        : BasePiece("Пешка", color, row, col) {
        std::cout << "[Pawn] Constructed\n";
    }

    Pawn::~Pawn() { std::cout << "[Pawn] Destroyed\n"; }

    std::string Pawn::GetMovePattern() const { return "на 1 клетку вперед"; }

    std::string Pawn::Describe() const {
        return BasePiece::Describe() + " | Особенность: превращается на последней линии";
    }

    std::unique_ptr<BasePiece> Pawn::Clone() const { return std::make_unique<Pawn>(*this); }

    void Pawn::ActivateShield() {
        m_hasShield = true;
        std::cout << "[Пешка] Активирован щит!\n";
    }

    bool Pawn::IsShieldActive() const { return m_hasShield; }

}