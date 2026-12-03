#include <iostream>
#include <memory>
#include <vector>
#include <string>

#include "Pawn.hpp"
#include "Knight.hpp"
#include "Bishop.hpp"       
#include "IArtifactBehavior.hpp"
#include "Exceptions.hpp"

using namespace chess;

void TryActivateShield(BasePiece& piece) {
    if (auto* shieldable = dynamic_cast<IShieldable*>(&piece)) {
        shieldable->ActivateShield();
        std::cout << "Щит активирован для: " << piece.GetName() << "\n";
    }
    else {
        std::cout << piece.GetName() << " не умеет использовать щит.\n";
    }
}

class Player {
private:
    std::unique_ptr<IArtifactBehavior> m_currentArtifact;
public:
    Player(std::unique_ptr<IArtifactBehavior> artifact) : m_currentArtifact(std::move(artifact)) {}
    void SetArtifact(std::unique_ptr<IArtifactBehavior> artifact) { m_currentArtifact = std::move(artifact); }
    void UseArtifact() const { std::cout << "Игрок использует артефакт: " << m_currentArtifact->Use() << "\n"; }
};

int main() {
    setlocale(LC_ALL, "Russian");

    std::cout << "========== 1. Множественное наследование и Интерфейсы ==========\n";
    Pawn pawn("White", 1, 0);
    Knight knight("Black", 7, 1);
    Bishop bishop("White", 0, 2); 

    std::cout << "\n========== 2. Использование интерфейса через dynamic_cast ==========\n";
    TryActivateShield(pawn);  
    TryActivateShield(bishop); 
    TryActivateShield(knight); 

    std::cout << "\n========== 3. Раннее и позднее связывание ==========\n";
    std::vector<std::unique_ptr<BasePiece>> pieces;
    pieces.push_back(std::make_unique<Pawn>("White", 2, 2));
    pieces.push_back(std::make_unique<Knight>("Black", 5, 5));
    pieces.push_back(std::make_unique<Bishop>("White", 0, 2)); 

    for (const auto& p : pieces) {
        std::cout << "Тип (Раннее): " << p->BasePiece::GetKind() << "\n";
        std::cout << "Описание (Позднее): " << p->Describe() << "\n\n";
    }

    std::cout << "========== 4. Конфигурирование поведения ==========\n";
    Player player(std::make_unique<ShieldArtifact>());
    player.UseArtifact();
    std::cout << "Меняем артефакт...\n";
    player.SetArtifact(std::make_unique<TeleportArtifact>());
    player.UseArtifact();

    std::cout << "\n========== 5. Исключения ==========\n";
    try {
        std::cout << "Пытаемся переместить пешку на (3, 3)...\n";
        pawn.MoveTo(3, 3);
        std::cout << "Успешный ход!\n";

        std::cout << "Пытаемся переместить коня на (10, 10)...\n";
        knight.MoveTo(10, 10);
    }
    catch (const InvalidMoveException& e) {
        std::cout << "Поймано исключение: " << e.what() << "\n";
    }
    catch (const std::exception& e) {
        std::cout << "Общая ошибка: " << e.what() << "\n";
    }

    return 0;
}