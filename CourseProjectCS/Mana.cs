using System;

namespace Chess
{
    public readonly struct Mana : IComparable<Mana>, IEquatable<Mana>
    {
        public long Amount { get; }

        public Mana(long amount) => Amount = amount;

        // Перегрузка арифметических операторов
        public static Mana operator +(Mana left, Mana right) => new(left.Amount + right.Amount);
        public static Mana operator *(Mana mana, int count) => new(mana.Amount * count);
        public static Mana operator *(int count, Mana mana) => new(mana.Amount * count);

        // Перегрузка операторов сравнения
        public static bool operator <(Mana left, Mana right) => left.Amount < right.Amount;
        public static bool operator >(Mana left, Mana right) => left.Amount > right.Amount;

        // == и != в C# перегружаются только парой
        public static bool operator ==(Mana left, Mana right) => left.Amount == right.Amount;
        public static bool operator !=(Mana left, Mana right) => !(left == right);

        // Обязательные методы при перегрузке ==
        public override bool Equals(object? obj) => obj is Mana other && Equals(other);
        public bool Equals(Mana other) => this == other;
        public override int GetHashCode() => Amount.GetHashCode();

        public int CompareTo(Mana other) => Amount.CompareTo(other.Amount);

        // Аналог перегрузки operator<< в C++
        public override string ToString() => $"{Amount} единиц маны";
    }
}