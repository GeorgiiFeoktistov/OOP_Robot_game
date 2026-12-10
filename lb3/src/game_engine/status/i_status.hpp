#pragma once

#include <algorithm>

enum class StatusType {
    kSlow,
    kOverload,
    kBurn,
    kShield,
    kItemGiver
};

class CombatUnit;

class IStatus {
public:
    virtual ~IStatus() = default;

    virtual StatusType get_type() const = 0;
    virtual int get_value() const = 0;
    virtual void add_value(int val) = 0;
    virtual bool is_expired() const = 0;

    virtual void on_apply(CombatUnit& unit) = 0;
    virtual void on_turn_end(CombatUnit& unit) = 0;
    virtual bool can_move() const = 0;
    virtual bool on_try_use_ability() = 0;
    virtual int absorb_damage(int dmg) = 0;

    virtual IStatus* clone() const = 0;
};