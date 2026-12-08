#pragma once
#include <string>

namespace chess {
    // Интерфейс поведения (контракт для артефактов)
    class IArtifactBehavior {
    public:
        virtual ~IArtifactBehavior() = default;
        virtual std::string Use() const = 0;
    };

    // Артефакт 1: Щит
    class ShieldArtifact : public IArtifactBehavior {
    public:
        std::string Use() const override {
            return "Активирован артефакт Щит. Фигура защищена от следующей атаки!";
        }
    };

    // Артефакт 2: Телепорт
    class TeleportArtifact : public IArtifactBehavior {
    public:
        std::string Use() const override {
            return "Активирован артефакт Телепорт. Фигура перемещена на свободную клетку!";
        }
    };
}