using System;

namespace Chess
{
    public sealed class GameLogger : IDisposable
    {
        public GameLogger()
        {
            // Имитируем открытие файла или потока для записи
            Console.WriteLine("[GameLogger] Журнал партии открыт. Начинаем запись событий.");
        }

        public void Write(string text)
        {
            Console.WriteLine($"[Запись в журнал]: {text}");
        }

        public void Dispose()
        {
            // Этот метод вызовется автоматически в конце блока using
            Console.WriteLine("[GameLogger] Журнал партии закрыт. Все ресурсы освобождены (вызван Dispose).");
        }
    }
}