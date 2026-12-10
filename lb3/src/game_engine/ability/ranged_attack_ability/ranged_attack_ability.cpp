#include "ranged_attack_ability.hpp"

AbilityType RangedAttackAbility::get_type() const {
    return AbilityType::kRangedAttack;
}

AbilityStats RangedAttackAbility::get_initial_stats() const {
    return {AbilityType::kRangedAttack, 1, 3, 30, 30};
}

void RangedAttackAbility::upgrade_stats(AbilityStats& stats) const {
    stats.level++;
    stats.power += 15;
}

bool RangedAttackAbility::use(CombatUnit& caster, const AbilityStats& stats,
                              int target_h, int target_w,
                              Field& field, std::unordered_map<int, Unit*>& units,
                              EventQueue& event_queue) const {
    if (caster.get_sta() < stats.energy_cost) {
        event_queue.push({EventType::kAbilityError, caster.get_id()});
        return false;
    }

    auto [ch, cw] = field.get_coords(caster.get_id());
    int dh = target_h - ch;
    int dw = target_w - cw;

    if (!field.is_valid_coords(target_h, target_w) ||
        dh * dh + dw * dw > stats.radius * stats.radius ||
        !field.is_occupied(target_h, target_w))
    {
        event_queue.push({
            EventType::kAbilityError, caster.get_id(), -1, 0, target_h, target_w
        });
        return false;
    }

    int tid = field.get_id_unit(target_h, target_w);
    if (tid == caster.get_id()) return false;

    caster.changed_sta(-stats.energy_cost);
    Unit* target = units.at(tid);
    target->changed_hp(-stats.power);

    event_queue.push({
        EventType::kAbilityUsed, caster.get_id(), tid,
        static_cast<int>(stats.type), target_h, target_w
    });
    event_queue.push({EventType::kAttacked, caster.get_id(), tid, stats.power});

    CombatUnit* combat_target = dynamic_cast<CombatUnit*>(target);
    if (combat_target && target->get_hp() > 0) {
        combat_target->add_status(new BurnStatus(3, 10));
        event_queue.push({
            EventType::kStatusApplied, caster.get_id(), tid,
            static_cast<int>(StatusType::kBurn)
        });
    }

    return true;
}