using System;

namespace Chess
{
    public readonly struct Mana : IComparable<Mana>, IEquatable<Mana>
    {
        public long Amount { get; }

        public Mana(long amount) => Amount = amount;

        public static Mana operator +(Mana left, Mana right) =>
            new(left.Amount + right.Amount);

        public static Mana operator *(Mana mana, int count) =>
            new(mana.Amount * count);

        public static Mana operator *(int count, Mana mana) =>
            new(mana.Amount * count);

        public static bool operator <(Mana left, Mana right) =>
            left.Amount < right.Amount;

        public static bool operator >(Mana left, Mana right) =>
            left.Amount > right.Amount;

        public static bool operator <=(Mana left, Mana right) =>
            left.Amount <= right.Amount;

        public static bool operator >=(Mana left, Mana right) =>
            left.Amount >= right.Amount;

        public static bool operator ==(Mana left, Mana right) =>
            left.Amount == right.Amount;

        public static bool operator !=(Mana left, Mana right) =>
            left.Amount != right.Amount;

        public override bool Equals(object? obj) =>
            obj is Mana other && Equals(other);

        public bool Equals(Mana other) => Amount == other.Amount;

        public override int GetHashCode() => Amount.GetHashCode();

        public int CompareTo(Mana other) => Amount.CompareTo(other.Amount);

        public override string ToString() => $"{Amount} маны";
    }
}