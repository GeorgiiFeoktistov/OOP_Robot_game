#include "teleport_ability.hpp"

AbilityType TeleportAbility::get_type() const {
    return AbilityType::kTeleport;
}

AbilityStats TeleportAbility::get_initial_stats() const {
    return {AbilityType::kTeleport, 1, 5, 0, 40};
}

void TeleportAbility::upgrade_stats(AbilityStats& stats) const {
    stats.level++;
    stats.energy_cost = std::max(10, stats.energy_cost - 10);
}

bool TeleportAbility::use(CombatUnit& caster, const AbilityStats& stats,
                          int target_h, int target_w,
                          Field& field, std::unordered_map<int, Unit*>&,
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
        !field.is_passable(target_h, target_w) ||
        field.is_occupied(target_h, target_w))
    {
        event_queue.push({
            EventType::kAbilityError, caster.get_id(), -1, 0, target_h, target_w
        });
        return false;
    }

    if (field.move_unit(caster.get_id(), caster.get_size_h(),
                        caster.get_size_w(), target_h, target_w)) 
    {
        caster.changed_sta(-stats.energy_cost);

        event_queue.push({
            EventType::kAbilityUsed, caster.get_id(), -1,
            static_cast<int>(stats.type), target_h, target_w
        });

        event_queue.push({
            EventType::kUnitMoved, caster.get_id(), -1, 0, target_h, target_w
        });
        
        return true;
    }

    return false;
}