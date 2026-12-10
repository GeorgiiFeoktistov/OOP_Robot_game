#include "building_unit.hpp"

BuildingUnit::BuildingUnit(int id, int max_hp, UnitTeam team)
    : Unit(id, max_hp, team)
{}

void BuildingUnit::tick() {
    current_turns_++;
}

bool BuildingUnit::check() const {
    return current_turns_ >= turns_to_action_;
}

int BuildingUnit::get_turns_to_action() const {
    return turns_to_action_;
}

int BuildingUnit::get_current_turns() const {
    return current_turns_;
}

void BuildingUnit::set_turns_state(int turns_to_action, int current_turns) {
    turns_to_action_ = std::max(1, turns_to_action);
    current_turns_ = std::max(0, current_turns);
}

GameAction BuildingUnit::get_action() {
    return {GameActionType::kNoAction};
}