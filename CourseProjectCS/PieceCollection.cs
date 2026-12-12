using System;
using System.Collections.Generic;

namespace Chess
{
    // Ограничение: тип T должен быть наследником BasePiece
    public class PieceCollection<T> where T : BasePiece
    {
        private readonly List<T> _pieces = new();

        public void Add(T piece) => _pieces.Add(piece);

        public int Size => _pieces.Count;

        // Индексатор для доступа по индексу
        public T this[int index] => _pieces[index];

        // Обобщенный метод с ограничением (U должен быть наследником T)
        public void TakeAll<U>(PieceCollection<U> other) where U : T
        {
            for (int i = 0; i < other.Size; i++)
            {
                _pieces.Add(other[i]);
            }
        }
    }
}