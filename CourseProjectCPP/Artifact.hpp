#pragma once
#include "Types.hpp"
#include <memory>
#include <span>
#include <string>
#include <vector>

namespace chess {

    class Player;
    class Board;

    class Artifact {
    protected:
        ArtifactType m_type;
        int m_cost;
        std::string m_name;
    public:
        Artifact(ArtifactType type, int cost, std::string name);
        virtual ~Artifact() = default;

        ArtifactType GetType() const { return m_type; }
        int GetCost() const { return m_cost; }
        const std::string& GetName() const { return m_name; }

        virtual bool Apply(Player& player, Board& board, std::span<const Position> targets) = 0;
        virtual std::string Describe() const = 0;
    };

    class ShieldArtifact final : public Artifact {
    public:
        ShieldArtifact();
        bool Apply(Player& player, Board& board, std::span<const Position> targets) override;
        std::string Describe() const override;
    };

    class ExchangeArtifact final : public Artifact {
    public:
        ExchangeArtifact();
        bool Apply(Player& player, Board& board, std::span<const Position> targets) override;
        std::string Describe() const override;
    };

    class BoostArtifact final : public Artifact {
    public:
        BoostArtifact();
        bool Apply(Player& player, Board& board, std::span<const Position> targets) override;
        std::string Describe() const override;
    };

    class SourceArtifact final : public Artifact {
    public:
        SourceArtifact();
        bool Apply(Player& player, Board& board, std::span<const Position> targets) override;
        std::string Describe() const override;
    };

    class TeleportArtifact final : public Artifact {
    public:
        TeleportArtifact();
        bool Apply(Player& player, Board& board, std::span<const Position> targets) override;
        std::string Describe() const override;
    };

    std::unique_ptr<Artifact> CreateRandomArtifact();

} // namespace chess