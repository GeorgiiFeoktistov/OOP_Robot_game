#pragma once

#include "../game_engine/ability/i_ability.hpp"
#include "../game_engine/status/i_status.hpp"
#include "../game_engine/item/item.hpp"
#include "../game_engine/unit/unit.hpp"

#include <vector>
#include <utility>

struct StatusSnapshot {
    int type = 0;
    int value = 0;
};

struct CellStatusSnapshot {
    int h = 0;
    int w = 0;
    int type = 0;
    int value = 0;
};

struct UnitSnapshot {
    bool is_factory = false;
    int id = 0;
    int team = 0;
    int h = 0;
    int w = 0;

    int hp = 0;
    int max_hp = 0;

    int dmg = 0;
    int temp_dmg = 0;
    int sta = 0;
    int max_sta = 0;
    int rank = 1;
    int xp = 0;
    int max_xp = 100;

    int turns_to_action = 1;
    int current_turns = 0;

    std::vector<AbilityStats> abilities;
    std::vector<StatusSnapshot> statuses;
    std::vector<Item> inventory;
};

struct GameSnapshot {
    int game_mode = 1;
    int current_level = 1;
    int current_player_rank = 1;
    int initial_player_ability = 0;
    int next_id = 1;

    int field_height = 20;
    int field_width = 20;

    std::vector<std::pair<int, int>> walls;
    std::vector<CellStatusSnapshot> cell_statuses;
    std::vector<bool> fog_explored;
    std::vector<UnitSnapshot> units;
};