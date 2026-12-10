#pragma once

#include "../i_ability.hpp"
#include "../../unit/combat_unit/combat_unit.hpp"
#include "../../../event_queue/event_queue.hpp"
#include "../../status/shield_status/shield_status.hpp"

class HealAbility : public IAbility {
public:
    ~HealAbility() override = default;

    AbilityType get_type() const override;
    AbilityStats get_initial_stats() const override;
    void upgrade_stats(AbilityStats& stats) const override;
    bool use(
        CombatUnit& caster,
        const AbilityStats& stats,
        int target_h,
        int target_w,
        Field& field,
        std::unordered_map<int, Unit*>& units,
        EventQueue& event_queue
    ) const override;
};