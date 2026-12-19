#include <iostream>
#include <vector>
#include <memory>
#include <string>
#include <concepts>

#include "Pawn.hpp"
#include "Knight.hpp"
#include "Mana.hpp"
#include "PieceCollection.hpp"

using namespace chess;

// Перегрузка функций (Поиск по имени)
BasePiece* FindPiece(const std::vector<std::unique_ptr<BasePiece>>& pieces, std::string_view name) {
    for (const auto& p : pieces) {
        if (p->GetName() == name) return p.get();
    }
    return nullptr;
}

// Перегрузка функций (Поиск по координатам)
BasePiece* FindPiece(const std::vector<std::unique_ptr<BasePiece>>& pieces, int row, int col) {
    for (const auto& p : pieces) {
        // ИСПОЛЬЗУЕМ НОВЫЕ ГЕТТЕРЫ ЗДЕСЬ:
        if (p->GetRow() == row && p->GetCol() == col) return p.get();
    }
    return nullptr;
}

// Дружественная функция для вывода иерархии
std::ostream& operator<<(std::ostream& out, const BasePiece& piece) {
    return out << piece.Describe();
}

// Шаблонная функция с концептом
template <typename T>
concept Numeric = std::integral<T> || std::floating_point<T>;

template <Numeric T>
double CalculatePercentage(T part, T total) {
    if (total == 0) throw std::invalid_argument("Деление на ноль!");
    return 100.0 * static_cast<double>(part) / static_cast<double>(total);
}

int main() {
    setlocale(LC_ALL, "Russian");

    std::cout << "========== 1. Перегрузка операторов (Класс Mana) ==========\n";
    Mana cost(10);
    Mana totalCost = cost * 3 + Mana(5); // Используем перегруженные операторы
    std::cout << "Общая стоимость: " << totalCost << "\n";
    std::cout << "cost < totalCost? " << std::boolalpha << (cost < totalCost) << "\n";

    std::cout << "\n========== 2. Дружественная функция вывода ==========\n";
    Pawn pawn("White", 1, 0);
    Knight knight("Black", 7, 1);
    std::cout << pawn << "\n";
    std::cout << knight << "\n";

    std::cout << "\n========== 3. Перегрузка функций ==========\n";
    std::vector<std::unique_ptr<BasePiece>> board;
    board.push_back(std::make_unique<Pawn>("White", 2, 2));
    board.push_back(std::make_unique<Knight>("Black", 5, 5));

    BasePiece* foundByName = FindPiece(board, "Пешка");
    if (foundByName) std::cout << "Найдено по имени: " << foundByName->GetName() << "\n";

    BasePiece* foundByCoord = FindPiece(board, 5, 5);
    if (foundByCoord) std::cout << "Найдено по координатам: " << foundByCoord->GetName() << "\n";

    std::cout << "\n========== 4. Шаблонная функция и концепт ==========\n";
    std::cout << "Процент (3 из 12): " << CalculatePercentage(3, 12) << "%\n";
    std::cout << "Процент (1.5 из 6.0): " << CalculatePercentage(1.5, 6.0) << "%\n";

    std::cout << "\n========== 5. Шаблонный класс PieceCollection ==========\n";
    PieceCollection<Pawn> pawns;
    pawns.Add(std::make_unique<Pawn>("White", 3, 3));
    pawns.Add(std::make_unique<Pawn>("White", 4, 4));
    std::cout << "Размер коллекции пешек: " << pawns.Size() << "\n";
    std::cout << "Первая пешка: " << pawns[0].GetName() << "\n";

    return 0;
}