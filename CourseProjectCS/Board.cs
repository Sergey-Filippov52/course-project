using System;
using System.Collections.Generic;
using System.Linq;

namespace Chess
{
    public class Board
    {
        public class Cell
        {
            public BasePiece? Piece;
            public Wizard? Wizard;
            public Artifact? Artifact;
        }

        private readonly Cell[,] _grid = new Cell[BoardConstants.Rows, BoardConstants.Cols];

        public Board()
        {
            for (int r = 0; r < BoardConstants.Rows; ++r)
                for (int c = 0; c < BoardConstants.Cols; ++c)
                    _grid[r, c] = new Cell();
        }

        public bool InBounds(Position p) =>
            p.Row >= 0 && p.Row < BoardConstants.Rows &&
            p.Col >= 0 && p.Col < BoardConstants.Cols;

        public Cell GetCell(Position p) => _grid[p.Row, p.Col];

        public BasePiece? GetPiece(Position p) =>
            InBounds(p) ? _grid[p.Row, p.Col].Piece : null;

        public Wizard? GetWizard(Position p) =>
            InBounds(p) ? _grid[p.Row, p.Col].Wizard : null;

        public Artifact? GetArtifact(Position p) =>
            InBounds(p) ? _grid[p.Row, p.Col].Artifact : null;

        public bool IsFreeForPiece(Position p)
        {
            if (!InBounds(p)) return false;
            Cell cell = _grid[p.Row, p.Col];
            return cell.Piece == null && cell.Wizard == null;
        }

        public bool IsCompletelyFree(Position p)
        {
            if (!InBounds(p)) return false;
            Cell cell = _grid[p.Row, p.Col];
            return cell.Piece == null && cell.Wizard == null && cell.Artifact == null;
        }

        public bool PlacePiece(BasePiece piece, Position p)
        {
            if (!IsFreeForPiece(p)) return false;
            piece.SetPosition(p);
            _grid[p.Row, p.Col].Piece = piece;
            return true;
        }

        public BasePiece? RemovePiece(Position p)
        {
            if (!InBounds(p)) return null;
            BasePiece? piece = _grid[p.Row, p.Col].Piece;
            _grid[p.Row, p.Col].Piece = null;
            return piece;
        }

        public bool PlaceArtifact(Artifact artifact, Position p)
        {
            if (!InBounds(p)) return false;
            Cell cell = _grid[p.Row, p.Col];
            if (cell.Artifact != null) return false;
            cell.Artifact = artifact;
            return true;
        }

        public Artifact? RemoveArtifact(Position p)
        {
            if (!InBounds(p)) return null;
            Artifact? art = _grid[p.Row, p.Col].Artifact;
            _grid[p.Row, p.Col].Artifact = null;
            return art;
        }

        public void SetWizard(Position p, Wizard? wizard)
        {
            if (InBounds(p)) _grid[p.Row, p.Col].Wizard = wizard;
        }

        public void MovePiece(Position from, Position to)
        {
            if (!InBounds(from) || !InBounds(to)) return;
            Cell src = _grid[from.Row, from.Col];
            if (src.Piece == null || !IsFreeForPiece(to)) return;
            BasePiece piece = src.Piece;
            src.Piece = null;
            piece.SetPosition(to);
            _grid[to.Row, to.Col].Piece = piece;
        }

        public void SwapPieces(BasePiece a, BasePiece b)
        {
            Position pa = a.Position;
            Position pb = b.Position;
            Cell ca = _grid[pa.Row, pa.Col];
            Cell cb = _grid[pb.Row, pb.Col];
            (ca.Piece, cb.Piece) = (cb.Piece, ca.Piece);
            if (ca.Piece != null) ca.Piece.SetPosition(pa);
            if (cb.Piece != null) cb.Piece.SetPosition(pb);
        }

        public IEnumerable<BasePiece> GetAllPieces() =>
            _grid.Cast<Cell>()
                 .Where(c => c.Piece != null)
                 .Select(c => c.Piece!);

        public IEnumerable<Wizard> GetAllWizards() =>
            _grid.Cast<Cell>()
                 .Where(c => c.Wizard != null)
                 .Select(c => c.Wizard!);

        private static char ArtifactSymbol(ArtifactType type) => type switch
        {
            ArtifactType.Shield => 'S',
            ArtifactType.Exchange => 'E',
            ArtifactType.Boost => 'U',
            ArtifactType.Source => 'O',
            ArtifactType.Teleport => 'T',
            _ => '?'
        };

        public void Print()
        {
            Console.Write("   ");
            for (int c = 0; c < BoardConstants.Cols; ++c)
                Console.Write($"{((char)('a' + c)),3}");
            Console.WriteLine();

            for (int r = BoardConstants.Rows - 1; r >= 0; --r)
            {
                Console.Write($"{r + 1,3}");
                for (int c = 0; c < BoardConstants.Cols; ++c)
                {
                    Cell cell = _grid[r, c];
                    char symbol = '.';
                    if (cell.Piece != null) symbol = cell.Piece.Symbol;
                    else if (cell.Wizard != null) symbol = 'W';
                    else if (cell.Artifact != null) symbol = ArtifactSymbol(cell.Artifact.Type);
                    Console.Write($"{symbol,3}");
                }
                Console.WriteLine();
            }
        }
    }
}