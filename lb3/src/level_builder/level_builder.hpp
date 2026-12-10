#pragma once

#include "../game_engine/status/i_status.hpp"
#include "../game_engine/unit/combat_unit/robot/robot.hpp"
#include "../game_engine/unit/building_unit/factory/factory.hpp"
#include "../game_engine/status/slow_status/slow_status.hpp"
#include "../game_engine/status/overload_status/overload_status.hpp"
#include "../game_engine/status/burn_status/burn_status.hpp"
#include "../game_engine/status/item_giver_status/item_giver_status.hpp"
#include "../game_engine/ability/splash_attack_ability/splash_attack_ability.hpp"
#include "../game_engine/ability/ranged_attack_ability/ranged_attack_ability.hpp"
#include "../game_engine/ability/heal_ability/heal_ability.hpp"
#include "../game_engine/ability/teleport_ability/teleport_ability.hpp"

#include <vector>
#include <utility>

class Unit;

struct UnitSpawnInfo {
    Unit* unit;
    int h;
    int w;
};

struct CellStatusSpawnInfo {
    int h;
    int w;
    IStatus* status;
};

struct LevelData {
    int height = 25;
    int width = 25;
    std::vector<std::pair<int, int>> walls;
    std::vector<CellStatusSpawnInfo> cell_statuses;
    std::vector<UnitSpawnInfo> starting_units;
    int next_id = 1;
};

class StandardLevelBuilder {
public:
    static Robot* create_player(int initial_player_ability);
    static LevelData build_random_level(int level_index, Robot* existing_player, int initial_player_ability = 0);
};