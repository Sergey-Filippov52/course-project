#include "Board.hpp"
#include <iostream>
#include <utility>

namespace chess {

    Board::Board() = default;

    bool Board::InBounds(Position p) const {
        return p.row >= 0 && p.row < BOARD_ROWS &&
            p.col >= 0 && p.col < BOARD_COLS;
    }

    Board::Cell& Board::GetCell(Position p) { return m_grid[p.row][p.col]; }
    const Board::Cell& Board::GetCell(Position p) const { return m_grid[p.row][p.col]; }

    BasePiece* Board::GetPiece(Position p) const {
        if (!InBounds(p)) return nullptr;
        return m_grid[p.row][p.col].piece.get();
    }

    Wizard* Board::GetWizard(Position p) const {
        if (!InBounds(p)) return nullptr;
        return m_grid[p.row][p.col].wizard;
    }

    Artifact* Board::GetArtifact(Position p) const {
        if (!InBounds(p)) return nullptr;
        return m_grid[p.row][p.col].artifact.get();
    }

    bool Board::IsFreeForPiece(Position p) const {
        if (!InBounds(p)) return false;
        const Cell& cell = m_grid[p.row][p.col];
        return cell.piece == nullptr && cell.wizard == nullptr;
    }

    bool Board::IsCompletelyFree(Position p) const {
        if (!InBounds(p)) return false;
        const Cell& cell = m_grid[p.row][p.col];
        return cell.piece == nullptr && cell.wizard == nullptr && cell.artifact == nullptr;
    }

    bool Board::PlacePiece(std::unique_ptr<BasePiece> piece, Position p) {
        if (!piece || !IsFreeForPiece(p)) return false;
        piece->SetPosition(p);
        m_grid[p.row][p.col].piece = std::move(piece);
        return true;
    }

    std::unique_ptr<BasePiece> Board::RemovePiece(Position p) {
        if (!InBounds(p)) return nullptr;
        return std::move(m_grid[p.row][p.col].piece);
    }

    bool Board::PlaceArtifact(std::unique_ptr<Artifact> artifact, Position p) {
        if (!artifact || !InBounds(p)) return false;
        Cell& cell = m_grid[p.row][p.col];
        if (cell.artifact != nullptr) return false;
        cell.artifact = std::move(artifact);
        return true;
    }

    std::unique_ptr<Artifact> Board::RemoveArtifact(Position p) {
        if (!InBounds(p)) return nullptr;
        return std::move(m