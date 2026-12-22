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

        public void AddArtifact(Artifact artifact) => _inventory.Add(artifact);

        public void RegisterPiece(BasePiece piece) => _pieces.Add(piece);

        public void UnregisterPiece(BasePiece piece) => _pieces.Remove(piece);

        public bool OwnsPiece(BasePiece piece) => _pieces.Contains(piece);

        public bool UseArtifact(int index, Board board, ReadOnlySpan<Position> targets)
        {
            if (index < 0 || index >= _inventory.Count) return false;
            Artifact artifact = _inventory[index];

            if (_mana.Amount < artifact.Cost) return false;
            if (!artifact.Apply(this, board, targets)) return false;

            // Для «Источника» списание и удвоение выполняет сам артефакт
            if (artifact.Type != ArtifactType.Source && artifact.Cost > 0)
                SpendMana(artifact.Cost);

            _inventory.RemoveAt(index);
            return true;
        }

        public string Describe()
        {
            var sb = new StringBuilder();
            sb.Append(BoardConstants.ColorToString(Color))
              .Append(", мана: ").Append(_mana.Amount)
              .Append(", артефакты:");
            if (_inventory.Count == 0)
                sb.Append(" нет");
            else
                foreach (var art in _inventory)
                    sb.Append(' ').Append(art.Name).Append('(').Append(art.Cost).Append(')');
            return sb.ToString();
        }
    }
}