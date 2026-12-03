using System;
using System.Collections.Generic;

namespace Chess
{
    internal class Program
    {
        static void TryActivateShield(BasePiece piece)
        {
            if (piece is IShieldable shieldable)
            {
                shieldable.ActivateShield();
                Console.WriteLine($"Щит активирован для: {piece.Name}");
            }
            else
            {
                Console.WriteLine($"{piece.Name} не умеет использовать щит.");
            }
        }

        static void Main(string[] args)
        {
            Console.OutputEncoding = System.Text.Encoding.UTF8;

            Console.WriteLine("========== 1. Множественное наследование и Интерфейсы ==========");
            Pawn pawn = new Pawn("White", 1, 0);
            Knight knight = new Knight("Black", 7, 1);
            Bishop bishop = new Bishop("White", 0, 2);

            Console.WriteLine("\n========== 2. Использование интерфейса через оператор is ==========");
            TryActivateShield(pawn);
            TryActivateShield(bishop);
            TryActivateShield(knight);

            Console.WriteLine("\n========== 3. Раннее и позднее связывание ==========");
            List<BasePiece> pieces = new List<BasePiece> { pawn, knight };

            foreach (var p in pieces)
            {
                Console.WriteLine($"Тип (Раннее): {p.GetKind()}");
                Console.WriteLine($"Описание (Позднее): {p.Describe()}\n");
            }

            Console.WriteLine("========== 4. Конфигурирование поведения ==========");
            Player player = new Player(new ShieldArtifact());
            player.UseArtifact();

            Console.WriteLine("Меняем артефакт...");
            player.SetArtifact(new TeleportArtifact());
            player.UseArtifact();

            Console.WriteLine("\n========== 5. Исключения и блок using ==========");
            using (GameLogger logger = new GameLogger())
            {
                try
                {
                    logger.Write("Пытаемся переместить пешку на (3, 3)...");
                    pawn.MoveTo(3, 3);
                    logger.Write("Успешный ход!");

                    logger.Write("Пытаемся переместить коня на (10, 10)...");
                    knight.MoveTo(10, 10);
                }
                catch (InvalidMoveException ex)
                {
                    logger.Write($"Поймано исключение: {ex.Message}");
                }
                catch (Exception ex)
                {
                    logger.Write($"Общая ошибка: {ex.Message}");
                }
            }

            Console.WriteLine("\n========== 6. Стандартный интерфейс IComparable ==========");
            pieces.Sort();
            Console.WriteLine("Фигуры отсортированы по имени:");
            foreach (var p in pieces)
            {
                Console.WriteLine(p.Name);
            }
        }
    }
}