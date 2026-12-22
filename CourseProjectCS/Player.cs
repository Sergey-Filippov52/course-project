using System;
using System.Collections.Generic;
using System.Linq;
using System.Runtime.InteropServices;
using System.Text;

namespace Chess
{
    public class Player
    {
        private Mana _mana;
        private readonly List<Artifact> _inventory = new();
        private readonly List<BasePiece> _pieces = new();

        public PieceColor Color { get; }
        public Mana Mana => _mana;
        public IReadOnlyList<Artifact> Inventory => _inventory;
        public IReadOnlyList<BasePiece> Pieces => _pieces;

        // Демонстрация Span<T> из ЛР7: окно на внутренний список фигур без копирования
        public ReadOnlySpan<BasePiece> PiecesSpan => CollectionsMarshal.AsSpan(_pieces);

        public Player(PieceColor color)
        {
            Color = color;
            _mana = new Mana(0);
        }

        public void AddMana(Mana amount) => _mana = _mana + amount;

        public bool SpendMana(int amount)
        {
            if (amount < 0 || _mana.Amount < amount) return false;
            _mana = new Mana(_mana.Amount - amount);
            return true;
        }

        public void SetMana(Mana amount) => _mana = amount;

        public void AddArtifact(Artifact artifact) => _inventory.Add