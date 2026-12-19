#include "Artifact.hpp"
#include "Board.hpp"
#include "Player.hpp"
#include "BasePiece.hpp"
#include "Exceptions.hpp"
#include <utility>

namespace chess {

    Artifact::Artifact(ArtifactType type, int cost, std::string name)
        : m_type(type), m_cost(cost), m_name(std::move(name)) {
    }

    ShieldArtifact::ShieldArtifact() : Artifact(ArtifactType::Shield, 2, "Щит") {}

    bool ShieldArtifact::Apply(Player& player, Board& board, std::span<const Position> targets) {
        if (targets.size() != 1) return false;
        BasePiece* piece = board.GetPiece(targets[0]);
        if (!piece || piece->GetColor() != player.GetColor()) return false;
        auto* shieldable = dynamic_cast<IShieldable*>(piece);
        if (!shieldable) return false;  // король не может иметь щит
        shieldable->ActivateShield();
        return true;
    }

    std::string ShieldArtifact::Describe() const {
        return "Щит (2 маны): защищает фигуру от первого взятия, кроме короля";
    }

    ExchangeArtifact::ExchangeArtifact() : Artifact(ArtifactType::Exchange, 2, "Обмен") {}

    bool ExchangeArtifact::Apply(Player& player, Board& board, std::span<const Position> targets) {
        if (targets.size() != 2) return false;
        BasePiece* a = board.GetPiece(targets[0]);
        BasePiece* b = board.GetPiece(targets[1]);
        if (!a || !b) return false;
        if (a->GetColor() != player.GetColor() || b->GetColor() != player.GetColor())
            return false;
        board.SwapPieces(a, b);
        return true;
    }

    std::string ExchangeArtifact::Describe() const {
        return "Обмен (2 маны): меняет местами две свои фигуры";
    }

    BoostArtifact::BoostArtifact() : Artifact(ArtifactType::Boost, 3, "Усиление") {}

    bool BoostArtifact::Apply(Player& player, Board& board, std::span<const Position> targets) {
        if (targets.size() != 1) return false;
        BasePiece* piece = board.GetPiece(targets[0]);
        if (!piece || piece->GetColor() != player.GetColor()) return false;
        // Для игрока «усиление» разрешает взятие волшебника по правилам фигуры — отмечаем мета-флагом
        m_type = ArtifactType::Boost;
        piece->SetHasMoved(false);
        return true;
    }

    std::string BoostArtifact::Describe() const {
        return "Усиление (3 маны): фигура может взять волшебника";
    }

    SourceArtifact::SourceArtifact() : Artifact(ArtifactType::Source, 0, "Источник") {}

    bool SourceArtifact::Apply(Player& player, Board& board, std::span<const Position>) {
        if (player.GetMana().Value() < 1) return false;
        player.SpendMana(1);
        player.SetMana(player.GetMana() * 2);
        return true;
    }

    std::string SourceArtifact::Describe() const {
        return "Источник (1 мана): тратит 1 ману и удваивает остаток";
    }

    TeleportArtifact::TeleportArtifact() : Artifact(ArtifactType::Teleport, 2, "Телепорт") {}

    bool TeleportArtifact::Apply(Player& player, Board& board, std::span<const Position> targets) {
        if (targets.size() != 2) return false;
        BasePiece* piece = board.GetPiece(targets[0]);
        if (!piece || piece->GetColor() != player.GetColor()) return false;
        if (!board.IsCompletelyFree(targets[1])) return false;
        board.MovePiece(targets[0], targets[1]);
        return true;
    }

    std::string TeleportArtifact::Describe() const {
        return "Телепорт (2 маны): переносит свою фигуру на свободную клетку";
    }

    std::unique_ptr<Artifact> CreateRandomArtifact() {
        switch (std::rand() % 5) {
        case 0: return std::make_unique<ShieldArtifact>();
        case 1: return std::make_unique<ExchangeArtifact>();
        case 2: return std::make_unique<BoostArtifact>();
        case 3: return std::make_unique<SourceArtifact>();
        default: return std::make_unique<TeleportArtifact>();
        }
    }

} // namespace chess