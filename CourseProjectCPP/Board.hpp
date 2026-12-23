#pragma once
#include "BasePiece.hpp"
#include "Artifact.hpp"
#include "Wizard.hpp"
#include <array>
#include <memory>
#include <vector>

namespace chess {

    class Board {
    public:
        struct Cell {
            std::unique_ptr<BasePiece> piece;
            Wizard* wizard = nullptr;
            std::unique_ptr<Artifact> artifact;
        };

        Board();

        bool InBounds(Position p) const;
        Cell& GetCell(Position p);
        const Cell& GetCell(Position p) const;

        BasePiece* GetPiece(Position p) const;
        Wizard* GetWizard(Position p) const;
        Artifact* GetArtifact(Position p) const;

        bool IsFreeForPiece(Position p) const;
        bool IsCompletelyFree(Position p) const;

        bool PlacePiece(std::unique_ptr<BasePiece> piece, Position p);
        std::unique_ptr<BasePiece> RemovePiece(Position p);

        bool PlaceArtifact(std::unique_ptr<Artifact> artifact, Position p);
        std::unique_ptr<Artifact> RemoveArtifact(Position p);

        void SetWizard(Position p, Wizard* wizard);
        void MovePiece(Position from, Position to);
        void SwapPieces(BasePiece* a, BasePiece* b);

        void Print() const;

    private:
        std::array<std::array<Cell, BOARD_COLS>, BOARD_ROWS> m_grid;
    };

} // namespace chess