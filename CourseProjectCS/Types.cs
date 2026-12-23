using System;
using System.Collections.Generic;

namespace Chess
{
    public enum PieceColor { White, Black }
    public enum PieceType { Pawn, Knight, Bishop, Rook, Queen, King }
    public enum ArtifactType { Shield, Exchange, Boost, Source, Teleport }

    public readonly record struct Position(int Row, int Col)
    {
        public string ToNotation() => $"{(char)('a' + Col)}{Row + 1}";
        public override string ToString() => ToNotation();
    }

    public static class BoardConstants
    {
        public const int Rows = 8;
        public const int Cols = 10;

        public static string ColorToString(PieceColor c) =>
            c == PieceColor.White ? "Белые" : "Чёрные";

        public static string PieceTypeToString(PieceType t) => t switch
        {
            PieceType.Pawn => "Пешка",
            PieceType.Knight => "Конь",
            PieceType.Bishop => "Слон",
            PieceType.Rook => "Ладья",
            PieceType.Queen => "Ферзь",
            PieceType.King => "Король",
            _ => "?"
        };

        public static string ArtifactTypeToString(ArtifactType t) => t switch
        {
            ArtifactType.Shield => "Щит",
            ArtifactType.Exchange => "Обмен",
            ArtifactType.Boost => "Усиление",
            ArtifactType.Source => "Источник",
            ArtifactType.Teleport => "Телепорт",
            _ => "?"
        };
    }

    public class ChessException : Exception
    {
        public ChessException(string message) : base(message) { }
    }

    public class InvalidMoveException : ChessException
    {
        public InvalidMoveException(string message)
            : base("Недопустимый ход: " + message) { }
    }

    public class WizardCaptureException : ChessException
    {
        public WizardCaptureException()
            : base("Нельзя взять волшебника без активированного усиления") { }
    }

    public interface IShieldable
    {
        void ActivateShield();
        bool IsShieldActive { get; }
        void BreakShield();
    }
}