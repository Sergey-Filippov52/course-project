#include "Knight.hpp"
namespace chess {
    Knight::Knight(std::string_view color, int row, int col) : BasePiece("Конь", color, row, col) {
        std::cout << "[Knight] Constructed\n";
    }
    Knight::~Knight() { std::cout << "[Knight] Destroyed\n"; }
    std::string Knight::GetMovePattern() const { return "буквой Г"; }
    std::string Knight::Describe() const { return "Могучий " + m_name; }
    std::unique_ptr<BasePiece> Knight::Clone() const { return std::make_unique<Knight>(*this); }
}