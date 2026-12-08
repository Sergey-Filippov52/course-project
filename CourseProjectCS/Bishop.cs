using System;

namespace Chess
{
    public class Bishop : BasePiece, IShieldable
    {
        public Bishop(string color, int row, int col) : base("Слон", color, row, col)
        {
            Console.WriteLine("[Bishop] Constructed");
        }

        public new string GetKind() => "Слон";
        public override string GetMovePattern() => "по диагонали";
        public override string Describe() => base.Describe() + " | Особенность: ходит только по своему цвету";
        public override BasePiece Clone() => new Bishop(Color, Position.Row, Position.Col);

        public void ActivateShield()
        {
            HasShield = true;
            Console.WriteLine("[Слон] Активирован щит!");
        }
        public bool IsShieldActive() => HasShield;
    }
}