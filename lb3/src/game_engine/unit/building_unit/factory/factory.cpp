#include "factory.hpp"

namespace fs = factory_specifications;

Factory::Factory(int id, UnitTeam team, int turns_to_action)
    : BuildingUnit(id, fs::kMaxHp, team)
{
    SizeH_ = fs::kSizeH;
    SizeW_ = fs::kSizeW;
    turns_to_action_ = turns_to_action;
}

GameAction Factory::get_action() {
    if (check()) {
        current_turns_ = 0;

        return {GameActionType::kSpawnUnit};
    }
    return {GameActionType::kNoAction};
}

int Factory::get_xp_reward() const {
    return fs::kXpPerKill;
}