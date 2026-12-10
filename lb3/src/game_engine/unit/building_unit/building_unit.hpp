#pragma once

#include "../unit.hpp"

class BuildingUnit : public Unit {
protected:
    int turns_to_action_ = 1;
    int current_turns_ = 0;

public:
    BuildingUnit(int id, int max_hp, UnitTeam team);
    ~BuildingUnit() override = default;

    void tick();
    bool check() const;

    int get_turns_to_action() const;
    int get_current_turns() const;
    void set_turns_state(int turns_to_action, int current_turns);

    virtual GameAction get_action();
};