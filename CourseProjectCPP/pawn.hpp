#pragma once
#include "BasePiece.hpp"
#include "IShieldable.hpp"

namespace chess {

    class Pawn final : public BasePiece, public IShieldable {
    public:
        Pawn(std::string_view color, int row, int col);
        ~Pawn() override;

        // Раннее связывание: скрываем метод базового класса
        std::string GetKind() const { return "Пешка"; }

        std::string GetMovePattern() const override;
        std::string Describe() const override;
        std::unique_ptr<BasePiece> Clone() const override;

        // Реализация интерфейса IShieldable
        void ActivateShield() override;
        bool IsShieldActive() const override;
    };

}