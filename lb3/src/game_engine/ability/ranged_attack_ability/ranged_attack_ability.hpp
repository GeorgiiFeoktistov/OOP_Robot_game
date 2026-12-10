#pragma once

#include "../i_ability.hpp"
#include "../../unit/combat_unit/combat_unit.hpp"
#include "../../field/field.hpp"
#include "../../../event_queue/event_queue.hpp"
#include "../../status/burn_status/burn_status.hpp"

class RangedAttackAbility : public IAbility {
public:
	~RangedAttackAbility() override = default;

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