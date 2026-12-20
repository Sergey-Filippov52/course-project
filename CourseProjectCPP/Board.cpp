#include "Board.hpp"
#include <iomanip>
#include <iostream>
#include <utility>

namespace chess {

    namespace {

        char ArtifactSymbol(ArtifactType type) {
            switch (type) {
            case ArtifactType::Shield: return 'S';
            case ArtifactType::Exchange: return 'E';
            case ArtifactType::Boost: return 'U';
            case ArtifactType::Source: return 'O';
            case ArtifactType::Teleport: return 'T';
            }
            return '?';
        }

    } // namespace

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
        return std::move(m_grid[p.row][p.col].artifact);
    }

    void Board::SetWizard(Position p, Wizard* wizard) {
        if (InBounds(p)) m_grid[p.row][p.col].wizard = wizard;
    }

    void Board::MovePiece(Position from, Position to) {
        if (!InBounds(from) || !InBounds(to)) return;
        Cell& src = m_grid[from.row][from.col];
        Cell& dst = m_grid[to.row][to.col];
        if (!src.piece || !IsFreeForPiece(to)) return;
        dst.piece = std::move(src.piece);
        dst.piece->SetPosition(to);
    }

    void Board::SwapPieces(BasePiece* a, BasePiece* b) {
        if (!a || !b) return;
        Position pa = a->GetPosition();
        Position pb = b->GetPosition();
        Cell& ca = m_grid[pa.row][pa.col];
        Cell& cb = m_grid[pb.row][pb.col];
        std::swap(ca.piece, cb.piece);
        if (ca.piece) ca.piece->SetPosition(pa);
        if (cb.piece) cb.piece->SetPosition(pb);
    }

    void Board::Print() const {
        std::cout << "   ";
        for (int c = 0; c < BOARD_COLS; ++c) {
            std::cout << std::setw(3) << static_cast<char>('a' + c);
        }
        std::cout << "\n";

        for (int r = BOARD_ROWS - 1; r >= 0; --r) {
            std::cout << std::setw(3) << (r + 1);
            for (int c = 0; c < BOARD_COLS; ++c) {
                const Cell& cell = m_grid[r][c];
                char symbol = '.';
                if (cell.piece) symbol = cell.piece->GetSymbol();
                else if (cell.wizard) symbol = 'W';
                else if (cell.artifact) symbol = ArtifactSymbol(cell.artifact->GetType());
                std::cout << std::setw(3) << symbol;
            }
            std::cout << "\n";
        }
    }

} // namespace chess