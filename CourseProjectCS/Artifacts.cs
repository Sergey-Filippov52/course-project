using System;

namespace Chess
{
    public abstract class Artifact
    {
        public ArtifactType Type { get; }
        public int Cost { get; }
        public string Name { get; }

        protected Artifact(ArtifactType type, int cost, string name)
        {
            Type = type;
            Cost = cost;
            Name = name;
        }

        public abstract bool Apply(Player player, Board board, ReadOnlySpan<Position> targets);
        public abstract string Describe();

        public static Artifact CreateRandom(Random rng)
        {
            return rng.Next(5) switch
            {
                0 => new ShieldArtifact(),
                1 => new ExchangeArtifact(),
                2 => new BoostArtifact(),
                3 => new SourceArtifact(),
                _ => new TeleportArtifact()
            };
        }
    }

    public sealed class ShieldArtifact : Artifact
    {
        public ShieldArtifact() : base(ArtifactType.Shield, 2, "Щит") { }

        public override bool Apply(Player player, Board board, ReadOnlySpan<Position> targets)
        {
            if (targets.Length != 1) return false;

            BasePiece? piece = board.GetPiece(targets[0]);
            if (piece == null || piece.Color != player.Color) return false;

            if (piece is IShieldable shieldable)
            {
                shieldable.ActivateShield();
                return true;
            }

            // Король не реализует IShieldable, поэтому щит на него не накладывается
            return false;
        }

        public override string Describe() =>
            "Щит (2 маны): защищает фигуру от первого взятия, кроме короля";
    }

    public sealed class ExchangeArtifact : Artifact
    {
        public ExchangeArtifact() : base(ArtifactType.Exchange, 2, "Обмен") { }

        public override bool Apply(Player player, Board board, ReadOnlySpan<Position> targets)
        {
            if (targets.Length != 2) return false;

            BasePiece? a = board.GetPiece(targets[0]);
            BasePiece? b = board.GetPiece(targets[1]);
            if (a == null || b == null) return false;
            if (a.Color != player.Color || b.Color != player.Color) return false;

            board.SwapPieces(a, b);
            return true;
        }

        public override string Describe() =>
            "Обмен (2 маны): меняет местами две свои фигуры";
    }

    public sealed class BoostArtifact : Artifact
    {
        public BoostArtifact() : base(ArtifactType.Boost, 3, "Усиление") { }

        public override bool Apply(Player player, Board board, ReadOnlySpan<Position> targets)
        {
            if (targets.Length != 1) return false;

            BasePiece? piece = board.GetPiece(targets[0]);
            if (piece == null || piece.Color != player.Color) return false;

            piece.SetBoostActive(true);
            return true;
        }

        public override string Describe() =>
            "Усиление (3 маны): фигура может взять волшебника";
    }

    public sealed class SourceArtifact : Artifact
    {
        public SourceArtifact() : base(ArtifactType.Source, 1, "Источник") { }

        public override bool Apply(Player player, Board board, ReadOnlySpan<Position> targets)
        {
            if (player.Mana.Amount < 1) return false;

            player.SpendMana(1);
            player.SetMana(player.Mana * 2);
            return true;
        }

        public override string Describe() =>
            "Источник (1 мана): тратит 1 ману и удваивает остаток";
    }

    public sealed class TeleportArtifact : Artifact
    {
        public TeleportArtifact() : base(ArtifactType.Teleport, 2, "Телепорт") { }

        public override bool Apply(Player player, Board board, ReadOnlySpan<Position> targets)
        {
            if (targets.Length != 2) return false;

            BasePiece? piece = board.GetPiece(targets[0]);
            if (piece == null || piece.Color != player.Color) return false;
            if (!board.IsCompletelyFree(targets[1])) return false;

            board.MovePiece(targets[0], targets[1]);
            return true;
        }

        public override string Describe() =>
            "Телепорт (2 маны): переносит свою фигуру на свободную клетку";
    }
}