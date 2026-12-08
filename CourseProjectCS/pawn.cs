using System;

namespace Chess
{
    public class Pawn : BasePiece, IShieldable
    {
        public Pawn(string color, int row, int col) : base("Пешка", color, row, col)
        {
            Console.WriteLine("[Pawn] Constructed");
        }

        // Раннее связывание: скрываем метод базового класса
        public new string GetKind() => "Пешка";

        public override string GetMovePattern() => "на 1 клетку вперед";
        public override string Describe() => base.Describe() + " | Особенность: превращается на последней линии";
        public override BasePiece Clone() => new Pawn(Color, Position.Row, Position.Col);

        public void ActivateShield()
        {
            HasShield = true;
            Console.WriteLine("[Пешка] Активирован щит!");
        }

        public bool IsShieldActive() => HasShield;
    }
}