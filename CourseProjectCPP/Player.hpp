#pragma once
#include "Types.hpp"
#include "Artifact.hpp"
#include "BasePiece.hpp"
#include "Mana.hpp"
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace chess {

    class Board;

    class Player {
    private:
        PieceColor m_color;
        Mana m_mana;
        std::vector<std::unique_ptr<Artifact>> m_inventory;
        std::vector<BasePiece*> m_pieces;

    public:
        explicit Player(PieceColor color);

        PieceColor GetColor() const { return m_color; }
        Mana GetMana() const { return m_mana; }

        void AddMana(Mana amount);
        bool SpendMana(int amount);
        void SetMana(Mana amount);

        void AddArtifact(std::unique_ptr<Artifact> artifact);
        const std::vector<std::unique_ptr<Artifact>>& GetInventory() const;

        void RegisterPiece(BasePiece* piece);
        void UnregisterPiece(BasePiece* piece);
        bool OwnsPiece(BasePiece* piece) const;
        const std::vector<BasePiece*>& GetPieces() const;

        bool UseArtifact(int index, Board& board, std::span<const Position> targets);

        std::string Describe() const;
    };

} // namespace chess