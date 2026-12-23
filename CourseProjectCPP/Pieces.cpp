#include "Pieces.hpp"
#include "Board.hpp"
#include <memory>

namespace chess {

    namespace {

        bool CanLandEmpty(const Board& board, Position p) {
            return board.InBounds(p) && board.GetPiece(p) == nullptr && board.GetWizard(p) == nullptr;
        }

        bool CanCapture(const Board& board, Position p, PieceColor color, bool boost) {
            if (!board.InBounds(p)) return false;
            if (BasePiece* piece = board.GetPiece(p)) return piece->GetColor() != color;
            if (board.GetWizard(p) != nullptr) return boost;
            return false;
        }

        bool CanStepOrCapture(const Board& board, Position p, PieceColor color, bool boost) {
            if (!board.InBounds(p)) return false;
            if (BasePiece* piece = board.GetPiece(p)) return piece->GetColor() != color;
            if (board.GetWizard(p) != nullptr) return boost;
            return true;
        }

        std::vector<Position> SlidingMoves(const Board& board, Position from, PieceColor color,
            bool boost, const std::vector<Position>& dirs) {
            std::vector<Position> moves;
            for (const Position& d : dirs) {
                int r = from.row + d.row;
                int c = from.col + d.col;
                while (board.InBounds({ r, c })) {
                    Position p{ r, c };
                    if (BasePiece* piece = board.GetPiece(p)) {
                        if (piece->GetColor() != color) moves.push_back(p);
                        break;
                    }
                    if (board.GetWizard(p) != nullptr) {
                        if (boost) moves.push_back(p);
                        break;
                    }
                    moves.push_back(p);
                    r += d.row;
                    c += d.col;
                }
            }
            return moves;
        }

    } // namespace

    Pawn::Pawn(PieceColor color, Position pos) : BasePiece(color, PieceType::Pawn, pos, 1) {}

    std::string Pawn::Describe() const {
        return BasePiece::Describe() + " (идЄт на 1 вперЄд)";
    }

    std::vector<Position> Pawn::GetValidMoves(const Board& board) const {
        std::vector<Position> moves;
        const int dir = (m_color == PieceColor::White) ? 1 : -1;
        const int startRow = (m_color == PieceColor::White) ? 1 : 6;

        Position one{ m_pos.row + dir, m_pos.col };
        if (CanLandEmpty(board, one)) {
            moves.push_back(one);
            if (m_pos.row == startRow) {
                Position two{ m_pos.row + 2 * dir, m_pos.col };
                if (CanLandEmpty(board, two)) moves.push_back(two);
            }
        }

        for (int dc : {-1, 1}) {
            Position diag{ m_pos.row + dir, m_pos.col + dc };
            if (CanCapture(board, diag, m_color, m_boostActive)) moves.push_back(diag);
        }
        return moves;
    }

    std::unique_ptr<BasePiece> Pawn::Clone() const { return std::make_unique<Pawn>(*this); }
    char Pawn::GetSymbol() const { return m_color == PieceColor::White ? 'P' : 'p'; }

    Knight::Knight(PieceColor color, Position pos) : BasePiece(color, PieceType::Knight, pos, 3) {}

    std::string Knight::Describe() const {
        return BasePiece::Describe() + " (ходит буквой √)";
    }

    std::vector<Position> Knight::GetValidMoves(const Board& board) const {
        std::vector<Position> moves;
        const Position offsets[] = {
            {2,1},{2,-1},{-2,1},{-2,-1},{1,2},{1,-2},{-1,2},{-1,-2}
        };
        for (const auto& o : offsets) {
            Position p{ m_pos.row + o.row, m_pos.col + o.col };
            if (CanStepOrCapture(board, p, m_color, m_boostActive)) moves.push_back(p);
        }
        return moves;
    }

    std::unique_ptr<BasePiece> Knight::Clone() const { return std::make_unique<Knight>(*this); }
    char Knight::GetSymbol() const { return m_color == PieceColor::White ? 'N' : 'n'; }

    Bishop::Bishop(PieceColor color, Position pos) : BasePiece(color, PieceType::Bishop, pos, 3) {}

    std::string Bishop::Describe() const {
        return BasePiece::Describe() + " (ходит по диагонали)";
    }

    std::vector<Position> Bishop::GetValidMoves(const Board& board) const {
        static const std::vector<Position> dirs{ {1,1},{1,-1},{-1,1},{-1,-1} };
        return SlidingMoves(board, m_pos, m_color, m_boostActive, dirs);
    }

    std::unique_ptr<BasePiece> Bishop::Clone() const { return std::make_unique<Bishop>(*this); }
    char Bishop::GetSymbol() const { return m_color == PieceColor::White ? 'B' : 'b'; }

    Rook::Rook(PieceColor color, Position pos) : BasePiece(color, PieceType::Rook, pos, 5) {}

    std::string Rook::Describe() const {
        return BasePiece::Describe() + " (ходит по вертикали и горизонтали)";
    }

    std::vector<Position> Rook::GetValidMoves(const Board& board) const {
        static const std::vector<Position> dirs{ {1,0},{-1,0},{0,1},{0,-1} };
        return SlidingMoves(board, m_pos, m_color, m_boostActive, dirs);
    }

    std::unique_ptr<BasePiece> Rook::Clone() const { return std::make_unique<Rook>(*this); }
    char Rook::GetSymbol() const { return m_color == PieceColor::White ? 'R' : 'r'; }

    Queen::Queen(PieceColor color, Position pos) : BasePiece(color, PieceType::Queen, pos, 9) {}

    std::string Queen::Describe() const {
        return BasePiece::Describe() + " (сама€ сильна€ фигура)";
    }

    std::vector<Position> Queen::GetValidMoves(const Board& board) const {
        static const std::vector<Position> dirs{
            {1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}
        };
        return SlidingMoves(board, m_pos, m_color, m_boostActive, dirs);
    }

    std::unique_ptr<BasePiece> Queen::Clone() const { return std::make_unique<Queen>(*this); }
    char Queen::GetSymbol() const { return m_color == PieceColor::White ? 'Q' : 'q'; }

    King::King(PieceColor color, Position pos) : BasePiece(color, PieceType::King, pos, 0) {}

    std::string King::Describe() const {
        return BasePiece::Describe() + " (главна€ фигура)";
    }

    std::vector<Position> King::GetValidMoves(const Board& board) const {
        std::vector<Position> moves;
        for (int dr = -1; dr <= 1; ++dr) {
            for (int dc = -1; dc <= 1; ++dc) {
                if (dr == 0 && dc == 0) continue;
                Position p{ m_pos.row + dr, m_pos.col + dc };
                if (CanStepOrCapture(board, p, m_color, m_boostActive)) moves.push_back(p);
            }
        }
        return moves;
    }

    std::unique_ptr<BasePiece> King::Clone() const { return std::make_unique<King>(*this); }
    char King::GetSymbol() const { return m_color == PieceColor::White ? 'K' : 'k'; }

    std::unique_ptr<BasePiece> CreatePiece(PieceType type, PieceColor color, Position pos) {
        switch (type) {
        case PieceType::Pawn: return std::make_unique<Pawn>(color, pos);
        case PieceType::Knight: return std::make_unique<Knight>(color, pos);
        case PieceType::Bishop: return std::make_unique<Bishop>(color, pos);
        case PieceType::Rook: return std::make_unique<Rook>(color, pos);
        case PieceType::Queen: return std::make_unique<Queen>(color, pos);
        case PieceType::King: return std::make_unique<King>(color, pos);
        }
        return nullptr;
    }

} // namespace chess