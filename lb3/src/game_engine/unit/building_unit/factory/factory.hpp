#pragma once

#include "../building_unit.hpp"

namespace factory_specifications {
    inline constexpr int kMaxHp = 500;
    inline constexpr int kXpPerKill = 50;
    inline constexpr int kStandartTurnsToSpawn = 10;
    inline constexpr int kSizeH = 2;
    inline constexpr int kSizeW = 2;
    inline constexpr int kRankRobot = 1;
}

class Factory : public BuildingUnit {
public:
    Factory(
        int id,
        UnitTeam team = UnitTeam::kEnemyTeam, 
        int turns_to_action = factory_specifications::kStandartTurnsToSpawn
    );

    ~Factory() override = default;

    GameAction get_action() override;
    int get_xp_reward() const override;
};