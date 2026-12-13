using System;
using System.Collections.Generic;
using System.Linq;

namespace Chess
{
    // Аналог std::variant
    public abstract record ActionData;
    public record NormalMove(string PieceName, int ToRow, int ToCol) : ActionData;
    public record CaptureMove(string PieceName, string CapturedName) : ActionData;
    public record Castling(string Color) : ActionData;

    internal class Program
    {
        static void Main()
        {
            Console.OutputEncoding = System.Text.Encoding.UTF8;

            // --- 1. Массив (array) ---
            Console.WriteLine("========== 1. Статический массив ==========");
            int[] pieceValues = { 1, 3, 3, 5, 9, 100 };
            Console.WriteLine($"Стоимость Коня: {pieceValues[1]}");

            Console.WriteLine("\n========== 2. Коллекции и LINQ ==========");
            var board = new List<BasePiece>
            {
                new Pawn("White", 1, 0),
                new Knight("Black", 7, 1),
                new Pawn("White", 2, 2),
                new Knight("White", 0, 1)
            };

            // Сортировка
            var sortedBoard = board.OrderBy(p => p.Name).ToList();
            Console.WriteLine("Отсортированные фигуры:");
            foreach (var p in sortedBoard)
            {
                Console.WriteLine($"- {p.Name} ({p.Color})");
            }

            // Поиск
            var found = board.FirstOrDefault(p => p.Color == "White" && p.Name == "Конь");
            if (found != null) Console.WriteLine("Найден белый Конь!");

            Console.WriteLine("\n========== 3. Вычисления LINQ ==========");
            var whitePieceNames = board
                .Where(p => p.Color == "White")
                .Select(p => p.Name);

            Console.WriteLine("Имена белых фигур (обход запроса):");
            foreach (var name in whitePieceNames)
            {
                Console.Write(name + " ");
            }
            Console.WriteLine();

            Console.WriteLine("\n========== 4. Словарь Dictionary ==========");
            var capturedPieces = new Dictionary<string, int>
            {
                { "Пешка", 2 },
                { "Конь", 1 }
            };
            capturedPieces["Пешка"] += 1;

            foreach (var kvp in capturedPieces)
            {
                Console.WriteLine($"Съедено {kvp.Key}: {kvp.Value}");
            }

            Console.WriteLine("\n========== 5. Окно Span<T> ==========");
            Span<int> valuesSpan = pieceValues;
            Span<int> firstThree = valuesSpan.Slice(0, 3);
            int sum = 0;
            foreach (int v in firstThree) sum += v;
            Console.WriteLine($"Сумма стоимостей первых 3 фигур: {sum}");

            // Pattern Matching (Аналог std::variant)
            Console.WriteLine("\n========== 6. Pattern Matching ==========");
            var moveLog = new List<ActionData>
            {
                new NormalMove("Пешка", 3, 3),
                new CaptureMove("Конь", "Пешка"),
                new Castling("White")
            };

            foreach (var action in moveLog)
            {
                string text = action switch
                {
                    NormalMove m => $"Ход: {m.PieceName} на ({m.ToRow},{m.ToCol})",
                    CaptureMove m => $"Взятие: {m.PieceName} съел {m.CapturedName}",
                    Castling c => $"Рокировка игрока: {c.Color}",
                    _ => "Неизвестное действие"
                };
                Console.WriteLine(text);
            }

            // Делегаты Func (Аналог std::function)
            Console.WriteLine("\n========== 7. Делегаты Func ==========");
            Func<int, int, bool> isValidCoordinate = (row, col) => row >= 0 && row <= 7 && col >= 0 && col <= 7;

            Console.WriteLine($"Координаты (4,4) валидны? {(isValidCoordinate(4, 4) ? "Да" : "Нет")}");
            Console.WriteLine($"Координаты (10,10) валидны? {(isValidCoordinate(10, 10) ? "Да" : "Нет")}");

            // Захват переменных (C# всегда захватывает по ссылке) 
            Console.WriteLine("\n========== 8. Захват переменных ==========");
            int limit = 10;
            // Лямбда захватывает переменную limit
            Func<int, bool> byValueOrRef = x => x > limit;

            limit = 30; // Меняем переменную после создания лямбды

            // захват по ссылке неявно
            Console.WriteLine($"Значение limit изменено на 30. Результат проверки 20 > limit: {(byValueOrRef(20) ? "True" : "False")}");
        }
    }
}