#pragma once
#include "BasePiece.hpp"
#include "IShieldable.hpp"

namespace chess {
    class Bishop final : public BasePiece, public IShieldable {
    public:
        Bishop(std::string_view color, int row, int col);
        ~Bishop() override;

        // Раннее связывание
        std::string GetKind() const { return "Слон"; }

        // Позднее связывание
        std::string GetMovePattern() const override;
        std::string Describe() const override;
        std::unique_ptr<BasePiece> Clone() const override;

        // Реализация интерфейса IShieldable
        void ActivateShield() override;
        bool IsShieldActive() const override;
    };
}