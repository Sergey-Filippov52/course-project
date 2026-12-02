using System;

namespace Chess
{
    public class Knight : BasePiece
    {
        public Knight(string color, int row, int col) : base("Конь", color, row, col)
        {
            Console.WriteLine("[Knight] Constructed");
        }

        public new string GetKind() => "Конь";

        public override string GetMovePattern() => "буквой Г";

        public override string Describe() => $"Могучий {Name} цвета {Color}";

        public override BasePiece Clone() => new Knight(Color, Position.Row, Position.Col);
    }
}