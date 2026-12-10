#include "heal_ability.hpp"

AbilityType HealAbility::get_type() const {
    return AbilityType::kHeal;
}

AbilityStats HealAbility::get_initial_stats() const {
    return {AbilityType::kHeal, 1, 0, 35, 30};
}

void HealAbility::upgrade_stats(AbilityStats& stats) const {
    stats.level++;
    stats.power += 15;
}

bool HealAbility::use(CombatUnit& caster, const AbilityStats& stats, int, int,
                      Field&, std::unordered_map<int, Unit*>&,
                      EventQueue& event_queue) const {
    if (caster.get_sta() < stats.energy_cost) {
        event_queue.push({EventType::kAbilityError, caster.get_id()});
        return false;
    }

    caster.changed_sta(-stats.energy_cost);

    int hp_before = caster.get_hp();
    int max_hp = caster.get_max_hp();
    int overheal = (hp_before + stats.power) - max_hp;

    caster.changed_hp(stats.power);

    event_queue.push({
        EventType::kAbilityUsed, caster.get_id(),
        caster.get_id(), static_cast<int>(stats.type)
    });

    event_queue.push({
        EventType::kHealed, caster.get_id(), caster.get_id(), stats.power
    });

    if (overheal > 0) {
        caster.add_status(new ShieldStatus(overheal));
        event_queue.push({
            EventType::kStatusApplied, caster.get_id(),
            caster.get_id(), static_cast<int>(StatusType::kShield)
        });
    }

    return true;
}