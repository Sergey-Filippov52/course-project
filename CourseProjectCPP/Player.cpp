#include "Player.hpp"
#include "Board.hpp"
#include <algorithm>
#include <sstream>
#include <utility>

namespace chess {

    Player::Player(PieceColor color) : m_color(color) {}

    void Player::AddMana(Mana amount) {
        m_mana += amount;
    }

    bool Player::SpendMana(int amount) {
        if (amount < 0 || m_mana.Value() < amount) return false;
        m_mana = Mana(m_mana.Value() - amount);
        return true;
    }

    void Player::SetMana(Mana amount) {
        m_mana = amount;
    }

    void Player::AddArtifact(std::unique_ptr<Artifact> artifact) {
        if (artifact) m_inventory.push_back(std::move(artifact));
    }

    const std::vector<std::unique_ptr<Artifact>>& Player::GetInventory() const {
        return m_inventory;
    }

    void Player::RegisterPiece(BasePiece* piece) {
        if (piece) m_pieces.push_back(piece);
    }

    void Player::UnregisterPiece(BasePiece* piece) {
        std::erase(m_pieces, piece);
    }

    bool Player::OwnsPiece(BasePiece* piece) const {
        return std::find(m_pieces.begin(), m_pieces.end(), piece) != m_pieces.end();
    }

    const std::vector<BasePiece*>& Player::GetPieces() const {
        return m_pieces;
    }

    bool Player::UseArtifact(int index, Board& board, std::span<const Position> targets) {
        if (index < 0 || index >= static_cast<int>(m_inventory.size())) return false;
        auto& artifact = m_inventory[index];
        if (m_mana.Value() < artifact->GetCost()) return false;
        if (!artifact->Apply(*this, board, targets)) return false;
        if (artifact->GetType() != ArtifactType::Source && artifact->GetCost() > 0) {
            SpendMana(artifact->GetCost());
        }
        m_inventory.erase(m_inventory.begin() + index);
        return true;
    }

    std::string Player::Describe() const {
        std::ostringstream out;
        out << ToString(m_color) << ", мана: " << m_mana.Value() << ", артефакты:";
        if (m_inventory.empty()) out << " нет";
        for (const auto& artifact : m_inventory) {
            out << " " << artifact->GetName() << "(" << artifact->GetCost() << ")";
        }
        return out.str();
    }

} // namespace chess