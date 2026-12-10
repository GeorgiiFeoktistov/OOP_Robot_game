#include "splash_attack_ability.hpp"

AbilityType SplashAttackAbility::get_type() const {
    return AbilityType::kSplashAttack;
}

AbilityStats SplashAttackAbility::get_initial_stats() const {
    return {AbilityType::kSplashAttack, 1, 1, 25, 35};
}

void SplashAttackAbility::upgrade_stats(AbilityStats& stats) const {
    stats.level++;
    stats.radius += 1;
}

bool SplashAttackAbility::use(CombatUnit& caster, const AbilityStats& stats, int, int,
                              Field& field, std::unordered_map<int, Unit*>& units,
                              EventQueue& event_queue) const {
    if (caster.get_sta() < stats.energy_cost) {
        event_queue.push({EventType::kAbilityError, caster.get_id()});
        return false;
    }

    auto [ch, cw] = field.get_coords(caster.get_id());
    int r_sq = stats.radius * stats.radius;
    std::unordered_set<int> hit_targets;

    for (int h = ch - stats.radius; h <= ch + stats.radius; ++h) {
        int dh = h - ch;
        int dh_sq = dh * dh;

        for (int w = cw - stats.radius; w <= cw + stats.radius; ++w) {
            if (!field.is_valid_coords(h, w)) continue;
            
            int dw = w - cw;
            if (dh_sq + dw * dw > r_sq) continue;

            if (field.is_occupied(h, w)) {
                int target_id = field.get_id_unit(h, w);
                if (target_id != caster.get_id()) {
                    hit_targets.insert(target_id);
                }
            }
        }
    }

    caster.changed_sta(-stats.energy_cost);
    event_queue.push({
        EventType::kAbilityUsed, caster.get_id(), -1, static_cast<int>(stats.type), ch, cw
    });

    for (int tid : hit_targets) {
        Unit* target = units.at(tid);
        target->changed_hp(-stats.power);
        event_queue.push({EventType::kAttacked, caster.get_id(), tid, stats.power});

        CombatUnit* combat_target = dynamic_cast<CombatUnit*>(target);
        if (combat_target && target->get_hp() > 0) {
            combat_target->add_status(new OverloadStatus());
            event_queue.push({
                EventType::kStatusApplied, caster.get_id(),
                tid, static_cast<int>(StatusType::kOverload)
            });
        }
    }
    return true;
}