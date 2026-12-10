#pragma once

#include <string>
#include <unordered_map>

enum class AbilityType {
    kSplashAttack = 0,
    kRangedAttack = 1,
    kHeal = 2,
    kTeleport = 3
};

struct AbilityStats {
    AbilityType type;
    int level = 1;
    int radius = 1;
    int power = 20;
    int energy_cost = 30;
};

class CombatUnit;
class Unit;
class Field;
class EventQueue;

class IAbility {
public:
    virtual ~IAbility() = default;

    virtual AbilityType get_type() const = 0;
    virtual AbilityStats get_initial_stats() const = 0;
    virtual void upgrade_stats(AbilityStats& stats) const = 0;

    virtual bool use(
        CombatUnit& caster,
        const AbilityStats& stats,
        int target_h,
        int target_w,
        Field& field,
        std::unordered_map<int, Unit*>& units,
        EventQueue& event_queue
    ) const = 0;
};