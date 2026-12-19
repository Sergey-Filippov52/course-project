#pragma once
#include <cstdint>
#include <string>

namespace chess {

    enum class PieceColor : std::uint8_t { White, Black };
    enum class PieceType : std::uint8_t { Pawn, Knight, Bishop, Rook, Queen, King };
    enum class ArtifactType : std::uint8_t { Shield, Exchange, Boost, Source, Teleport };

    struct Position {
        int row = 0;
        int col = 0;
        bool operator==(const Position&) const = default;
    };

    constexpr int BOARD_ROWS = 8;
    constexpr int BOARD_COLS = 10;

    inline std::string ToString(PieceColor c) {
        return c == PieceColor::White ? "Белые" : "Чёрные";
    }

    inline std::string ToString(PieceType t) {
        switch (t) {
        case PieceType::Pawn: return "Пешка";
        case PieceType::Knight: return "Конь";
        case PieceType::Bishop: return "Слон";
        case PieceType::Rook: return "Ладья";
        case PieceType::Queen: return "Ферзь";
        case PieceType::King: return "Король";
        }
        return "?";
    }

    inline std::string ToString(ArtifactType t) {
        switch (t) {
        case ArtifactType::Shield: return "Щит";
        case ArtifactType::Exchange: return "Обмен";
        case ArtifactType::Boost: return "Усиление";
        case ArtifactType::Source: return "Источник";
        case ArtifactType::Teleport: return "Телепорт";
        }
        return "?";
    }

    inline std::string ToString(Position p) {
        return "(" + std::to_string(p.row + 1) + "," + std::to_string(p.col + 1) + ")";
    }

} // namespace chess