#include <iostream>
#include <memory>
#include <vector>
#include <string>

#include "Pawn.hpp"
#include "Knight.hpp"
#include "IArtifactBehavior.hpp"
#include "Exceptions.hpp"

using namespace chess;

// Функция, работающая через интерфейс и проверку типа (dynamic_cast)
void TryActivateShield(BasePiece& piece) {
    // dynamic_cast проверяет, реализует ли объект интерфейс IShieldable
    if (auto* shieldable = dynamic_cast<IShieldable*>(&piece)) {
        shieldable->ActivateShield();
        std::cout << "Щит активирован для: " << piece.GetName() << "\n";
    }
    else {
        std::cout << piece.GetName() << " не умеет использовать щит.\n";
    }
}

// Класс Игрок, который использует артефакты (Демонстрация конфигурирования)
class Player {
private:
    // Храним объект поведения через умный указатель на интерфейс
    std::unique_ptr<IArtifactBehavior> m_currentArtifact;
public:
    Player(std::unique_ptr<IArtifactBehavior> artifact) : m_currentArtifact(std::move(artifact)) {}

    // Динамическое конфигурирование: меняем артефакт на лету
    void SetArtifact(std::unique_ptr<IArtifactBehavior> artifact) {
        m_currentArtifact = std::move(artifact);
    }

    void UseArtifact() const {
        std::cout << "Игрок использует артефакт: " << m_currentArtifact->Use() << "\n";
    }
};

int main() {
    setlocale(LC_ALL, "Russian");

    std::cout << "========== 1. Множественное наследование и Интерфейсы ==========\n";
    Pawn pawn("White", 1, 0);
    Knight knight("Black", 7, 1);

    std::cout << "\n========== 2. Использование интерфейса через dynamic_cast ==========\n";
    // Пешка наследует IShieldable, поэтому щит сработает
    TryActivateShield(pawn);
    // Конь не наследует IShieldable, поэтому выведется сообщение об ошибке
    TryActivateShield(knight);

    std::cout << "\n========== 3. Раннее и позднее связывание ==========\n";
    // Массив указателей на базовый класс
    std::vector<std::unique_ptr<BasePiece>> pieces;
    pieces.push_back(std::make_unique<Pawn>("White", 2, 2));
    pieces.push_back(std::make_unique<Knight>("Black", 5, 5));

    for (const auto& p : pieces) {
        // Раннее связывание (вызов невиртуального метода по типу указателя)
        std::cout << "Тип (Раннее): " << p->BasePiece::GetKind() << "\n";
        // Позднее связывание (вызов виртуального метода по реальному объекту)
        std::cout << "Описание (Позднее): " << p->Describe() << "\n\n";
    }

    std::cout << "========== 4. Конфигурирование поведения ==========\n";
    // Изначально у игрока есть Щит (статическое конфигурирование)
    Player player(std::make_unique<ShieldArtifact>());
    player.UseArtifact();

    std::cout << "Меняем артефакт...\n";
    // Подбираем Телепорт и меняем поведение (динамическое конфигурирование)
    player.SetArtifact(std::make_unique<TeleportArtifact>());
    player.UseArtifact();

    std::cout << "\n========== 5. Исключения ==========\n";
    try {
        std::cout << "Пытаемся переместить пешку на (3, 3)...\n";
        pawn.MoveTo(3, 3); // Успешно (в пределах доски 8x8)
        std::cout << "Успешный ход!\n";

        std::cout << "Пытаемся переместить коня на (10, 10)...\n";
        knight.MoveTo(10, 10); // Ошибка: выбросит InvalidMoveException
    }
    catch (const InvalidMoveException& e) {
        // Перехват частного исключения по константной ссылке
        std::cout << "Поймано исключение: " << e.what() << "\n";
    }
    catch (const std::exception& e) {
        // Общий перехват (сработает, если первое не подошло)
        std::cout << "Общая ошибка: " << e.what() << "\n";
    }

    return 0;
}