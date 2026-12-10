#pragma once

#include "unit/unit.hpp"
#include "unit/combat_unit/combat_unit.hpp"
#include "unit/combat_unit/robot/robot.hpp"
#include "unit/building_unit/building_unit.hpp"
#include "unit/building_unit/factory/factory.hpp"
#include "field/field.hpp"
#include "ability/i_ability.hpp"
#include "../level_builder/level_builder.hpp"
#include "../event_queue/event_queue.hpp"
#include "../i_command_executor.hpp"
#include "ability/splash_attack_ability/splash_attack_ability.hpp"
#include "ability/ranged_attack_ability/ranged_attack_ability.hpp"
#include "ability/heal_ability/heal_ability.hpp"
#include "ability/teleport_ability/teleport_ability.hpp"

#include <vector>
#include <unordered_map>

class GameEngine : public ICommandExecutor {
private:
    Field field_;
    EventQueue& event_queue_;
    std::unordered_map<int, Unit*> units_;
    std::unordered_map<AbilityType, IAbility*> ability_registry_;

    int next_id_ = 0;

    bool spawn_unit(Unit* unit_ptr, int t_h, int t_w, int new_id = -1);
    void apply_cell_statuses_to_unit(CombatUnit& unit, int h, int w);

    void cleanup_dead_units();
    bool execute_attack_action(CombatUnit& unit, Unit& other, int dmg);
    bool execute_heal_action(CombatUnit& unit, Unit& other, int hp);
    bool execute_bump(CombatUnit& unit, int t_h, int t_w);
    bool execute_factory_process(BuildingUnit& unit);
    bool execute_building_process(BuildingUnit& unit);
    bool execute_use_ability(CombatUnit& unit, AbilityType type, int t_h, int t_w);
    bool execute_use_item(Robot& robot, int item_idx);
    bool execute_choose_upgrade(CombatUnit& unit, AbilityType type);

public:
    GameEngine(LevelData& data, EventQueue& event_queue);
    ~GameEngine() override;

    const Field& get_field() const;
    const std::unordered_map<int, Unit*>& get_units() const;
    const std::unordered_map<AbilityType, IAbility*>& get_ability_registry() const;
    int get_next_id() const;

    Robot* extract_player();

    bool is_unit_alive(int id) const;
    bool has_enemies_alive() const;
    void end_round_maintenance();

    bool execute(ActionCommand& cmd) override;
};