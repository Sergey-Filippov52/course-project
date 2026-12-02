using System;

namespace Chess
{
    public abstract class BasePiece : IComparable<BasePiece>
    {
        private static int _createdCount = 0;
        public static int CreatedCount => _createdCount;

        public string Name { get; private set; }
        public string Color { get; private set; }
        protected bool HasShield { get; set; }

        public Position Position { get; private set; }

        protected BasePiece(string name, string color, int row, int col)
        {
            Name = name;
            Color = color;
            Position = new Position { Row = row, Col = col };
            _createdCount++;
            Console.WriteLine($"[BasePiece] Constructed: {Name}");
        }

        // Раннее связывание
        public string GetKind() => "Базовая фигура";

        // Позднее связывание
        public abstract string GetMovePattern();
        public virtual string Describe() => $"{Name} ({Color}) на [{Position.Row}, {Position.Col}] | Ходит: {GetMovePattern()}";

        public abstract BasePiece Clone();

        public void MoveTo(int row, int col)
        {
            if (row < 0 || row > 7 || col < 0 || col > 7)
            {
                throw new InvalidMoveException("Ошибка: Выход за пределы доски!");
            }
            Position = new Position { Row = row, Col = col };
        }

        public int CompareTo(BasePiece? other)
        {
            if (other == null) return 1;
            return string.Compare(Name, other?.Name, StringComparison.CurrentCulture);
        }
    }
}