using System;
using System.Collections.Generic;
using System.Linq;

namespace Chess
{
    public abstract record MoveRecord;

    public record MoveActionRecord(
        PieceColor Color,
        string PieceName,
        Position From,
        Position To,
        string? Captured) : MoveRecord;

    public record CastleRecord(PieceColor Color, bool KingSide) : MoveRecord;

    public record EnPassantRecord(
        PieceColor Color,
        Position From,
        Position To,
        Position CapturedPos) : MoveRecord;

    public record PromotionRecord(
        PieceColor Color,
        Position Pos,
        PieceType PromotedTo) : MoveRecord;

    public record ArtifactRecord(
        PieceColor Color,
        string ArtifactName,
        string Details) : MoveRecord;

    // Демонстрация IDisposable/using (ЛР3, ЛР5) и LinkedList<T> (ЛР7)
    public sealed class GameLogger : IDisposable
    {
        private readonly LinkedList<MoveRecord> _records = new();
        private readonly List<string> _formatted = new();
        private bool _disposed;

        // Демонстрация делегата Func и лямбда-выражения (ЛР7)
        public Func<MoveRecord, string> Formatter { get; set; }

        public int Count => _records.Count;

        public GameLogger()
        {
            Formatter = FormatDefault;
        }

        private static string FormatDefault(MoveRecord rec) => rec switch
        {
            MoveActionRecord m =>
                $"{BoardConstants.ColorToString(m.Color)}: {m.PieceName} " +
                $"{m.From.ToNotation()}->{m.To.ToNotation()}" +
                (m.Captured != null ? $" (взятие: {m.Captured})" : ""),
            CastleRecord c =>
                $"{BoardConstants.ColorToString(c.Color)}: рокировка ({(c.KingSide ? "короткая" : "длинная")})",
            EnPassantRecord e =>
                $"{BoardConstants.ColorToString(e.Color)}: взятие на проходе " +
                $"{e.From.ToNotation()}->{e.To.ToNotation()}",
            PromotionRecord p =>
                $"{BoardConstants.ColorToString(p.Color)}: превращение в " +
                $"{BoardConstants.PieceTypeToString(p.PromotedTo)} на {p.Pos.ToNotation()}",
            ArtifactRecord a =>
                $"{BoardConstants.ColorToString(a.Color)}: артефакт {a.ArtifactName} ({a.Details})",
            _ => "Действие"
        };

        public void Log(MoveRecord record)
        {
            _records.AddLast(record);
            _formatted.Add(Formatter(record));
        }

        public IReadOnlyList<string> GetFormattedRecords() => _formatted;

        public void Dispose()
        {
            if (_disposed) return;
            _disposed = true;
            Console.WriteLine($"[GameLogger] Журнал партии закрыт. Записей: {_records.Count}.");
        }
    }
}