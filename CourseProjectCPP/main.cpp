#include <iostream>
#include <vector>
#include <array>
#include <map>
#include <algorithm>
#include <ranges>
#include <variant>
#include <functional>
#include <span>
#include <memory>
#include <string>

#include "Pawn.hpp"
#include "Knight.hpp"

using namespace chess;

// --- 1. std::variant для описания действий ---
struct NormalMove {
    std::string pieceName;
    int toRow;
    int toCol;
};

struct CaptureMove {
    std::string pieceName;
    std::string capturedName;
};

struct Castling {
    std::string color;
};

using Action = std::variant<NormalMove, CaptureMove, Castling>;

// Шаблон для посещения variant
template <typename... Handlers>
struct Overloaded : Handlers... {
    using Handlers::operator()...;
};
template <typename... Handlers>
Overloaded(Handlers...) -> Overloaded<Handlers...>;


int main() {
    setlocale(LC_ALL, "Russian");

    // Контейнеры (std::array)
    std::cout << "========== 1. Статический массив std::array ==========\n";
    // Стоимость фигур: [Пешка, Конь, Слон, Ладья, Ферзь, Король]
    const std::array<int, 6> PIECE_VALUES{ 1, 3, 3, 5, 9, 100 };
    std::cout << "Стоимость Коня (индекс 1): " << PIECE_VALUES[1] << "\n";

    // 2. Контейнеры и Алгоритмы (std::vector, std::ranges)
    std::cout << "\n========== 2. Вектор и Алгоритмы ==========\n";
    std::vector<std::unique_ptr<BasePiece>> board;
    board.push_back(std::make_unique<Pawn>("White", 1, 0));
    board.push_back(std::make_unique<Knight>("Black", 7, 1));
    board.push_back(std::make_unique<Pawn>("White", 2, 2));
    board.push_back(std::make_unique<Knight>("White", 0, 1));

    // Сортировка лямбда-функцией
    std::ranges::sort(board, [](const auto& a, const auto& b) {
        return a->GetName() < b->GetName();
        });

    std::cout << "Отсортированные фигуры:\n";
    for (const auto& p : board) {
        std::cout << "- " << p->GetName() << " (" << p->GetColor() << ")\n";
    }

    // Поиск
    auto found = std::ranges::find_if(board, [](const auto& p) {
        return p->GetColor() == "White" && p->GetName() == "Конь";
        });
    if (found != board.end()) {
        std::cout << "Найден белый Конь!\n";
    }

    std::cout << "\n========== 3. Представления std::views ==========\n";
    // Берем только белые фигуры и выводим их имена (вычисления откладываются до цикла)
    auto whitePieceNames = board
        | std::views::filter([](const auto& p) { return p->GetColor() == "White"; })
        | std::views::transform([](const auto& p) { return p->GetName(); });

    std::cout << "Имена белых фигур (обход представления):\n";
    for (const auto& name : whitePieceNames) {
        std::cout << name << " ";
    }
    std::cout << "\n";

    std::cout << "\n========== 4. Ассоциативный контейнер std::map ==========\n";
    std::map<std::string, int> capturedPieces;
    capturedPieces["Пешка"] = 2;
    capturedPieces["Конь"] = 1;
    capturedPieces["Пешка"] += 1; // Стало 3

    for (const auto& [name, count] : capturedPieces) {
        std::cout << "Съедено " << name << ": " << count << "\n";
    }

    std::cout << "\n========== 5. Окно std::span ==========\n";
    // Функция, принимающая только первые 3 элемента массива
    auto printFirstThree = [](std::span<const int> values) {
        int sum = 0;
        for (int v : values) sum += v;
        return sum;
        };
    std::cout << "Сумма стоимостей первых 3 фигур: "
        << printFirstThree(std::span{ PIECE_VALUES }.first(3)) << "\n";

    std::cout << "\n========== 6. Безопасное объединение std::variant ==========\n";
    std::vector<Action> moveLog;
    moveLog.push_back(NormalMove{ "Пешка", 3, 3 });
    moveLog.push_back(CaptureMove{ "Конь", "Пешка" });
    moveLog.push_back(Castling{ "White" });

    for (const auto& action : moveLog) {
        std::visit(Overloaded{
            [](const NormalMove& m) { std::cout << "Ход: " << m.pieceName << " на (" << m.toRow << "," << m.toCol << ")\n"; },
            [](const CaptureMove& m) { std::cout << "Взятие: " << m.pieceName << " съел " << m.capturedName << "\n"; },
            [](const Castling& c) { std::cout << "Рокировка игрока: " << c.color << "\n"; }
            }, action);
    }

    std::cout << "\n========== 7. Обертка для функций std::function ==========\n";
    // Храним правило валидации хода в переменной
    std::function<bool(int, int)> isValidCoordinate = [](int row, int col) {
        return row >= 0 && row <= 7 && col >= 0 && col <= 7;
        };

    std::cout << "Координаты (4,4) валидны? " << (isValidCoordinate(4, 4) ? "Да" : "Нет") << "\n";
    std::cout << "Координаты (10,10) валидны? " << (isValidCoordinate(10, 10) ? "Да" : "Нет") << "\n";

    // Захват переменных лямбда-функциями
    std::cout << "\n========== 8. Захват по значению и ссылке ==========\n";
    int limit = 10;
    auto byValue = [limit](int x) { return x > limit; };
    auto byRef = [&limit](int x) { return x > limit; };

    limit = 30;

    std::cout << "Захват по значению (limit=10): " << (byValue(20) ? "True" : "False") << "\n";
    std::cout << "Захват по ссылке (limit=30): " << (byRef(20) ? "True" : "False") << "\n";

    return 0;
}