using System;
using System.Collections.Generic;
using System.Numerics;

namespace Chess
{
    internal class Program
    {
        // Перегрузка методов: поиск по имени
        static BasePiece? FindPiece(List<BasePiece> pieces, string name)
        {
            return pieces.Find(p => p.Name == name);
        }

        // Перегрузка методов: поиск по координатам
        static BasePiece? FindPiece(List<BasePiece> pieces, int row, int col)
        {
            return pieces.Find(p => p.Position.Row == row && p.Position.Col == col);
        }

        // Обобщенный метод с ограничением INumber (доступно в .NET 7+)
        static double CalculatePercentage<T>(T part, T total) where T : INumber<T>
        {
            if (total == T.Zero) throw new DivideByZeroException("Деление на ноль!");
            return 100.0 * double.CreateChecked(part) / double.CreateChecked(total);
        }

        static void Main()
        {
            Console.OutputEncoding = System.Text.Encoding.UTF8;

            Console.WriteLine("========== 1. Перегрузка операторов (Класс Mana) ==========");
            Mana cost = new Mana(10);
            Mana totalCost = cost * 3 + new Mana(5);
            Console.WriteLine($"Общая стоимость: {totalCost}");
            Console.WriteLine($"cost < totalCost? {cost < totalCost}");

            Console.WriteLine("\n========== 2. Переопределение ToString() ==========");
            Pawn pawn = new Pawn("White", 1, 0);
            Knight knight = new Knight("Black", 7, 1);
            Console.WriteLine(pawn.ToString());
            Console.WriteLine(knight.ToString());

            Console.WriteLine("\n========== 3. Перегрузка методов ==========");
            List<BasePiece> board = new() { new Pawn("White", 2, 2), new Knight("Black", 5, 5) };

            BasePiece? foundByName = FindPiece(board, "Пешка");
            if (foundByName != null) Console.WriteLine($"Найдено по имени: {foundByName.Name}");

            BasePiece? foundByCoord = FindPiece(board, 5, 5);
            if (foundByCoord != null) Console.WriteLine($"Найдено по координатам: {foundByCoord.Name}");

            Console.WriteLine("\n========== 4. Обобщенный метод (INumber) ==========");
            Console.WriteLine($"Процент (3 из 12): {CalculatePercentage(3, 12)}%");
            Console.WriteLine($"Процент (1.5 из 6.0): {CalculatePercentage(1.5, 6.0)}%");

            Console.WriteLine("\n========== 5. Обобщенный класс PieceCollection ==========");
            PieceCollection<Pawn> pawns = new();
            pawns.Add(new Pawn("White", 3, 3));
            pawns.Add(new Pawn("White", 4, 4));
            Console.WriteLine($"Размер коллекции пешек: {pawns.Size}");
            Console.WriteLine($"Первая пешка: {pawns[0].Name}");
        }
    }
}