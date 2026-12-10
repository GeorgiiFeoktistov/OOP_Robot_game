#include "level_builder.hpp"
#include <algorithm>
#include <cstdlib>

Robot* StandardLevelBuilder::create_player(int initial_player_ability) {
    Robot* player = new Robot(0, UnitTeam::kFriendTeam, 1);
    SplashAttackAbility splash;
    RangedAttackAbility ranged;
    HealAbility heal;
    TeleportAbility teleport;

    if (initial_player_ability == 0) player->add_or_upgrade_ability(splash);
    else if (initial_player_ability == 1) player->add_or_upgrade_ability(ranged);
    else if (initial_player_ability == 2) player->add_or_upgrade_ability(heal);
    else player->add_or_upgrade_ability(teleport);

    player->add_item(ItemType::kHealthPotion);
    return player;
}

LevelData StandardLevelBuilder::build_random_level(int level_index, Robot* existing_player, int initial_player_ability) {
    LevelData data;
    data.height = 25;
    data.width = 25;

    int wall_count = std::min(120, 40 + (level_index - 1) * 10);
    for (int i = 0; i < wall_count; ++i) {
        int h = std::rand() % data.height;
        int w = std::rand() % data.width;
        if ((h <= 4 && w <= 4) || (h >= 17 && w >= 17)) continue;
        data.walls.push_back({h, w});
    }

    int two_status_chance = std::min(15, 3 + (level_index - 1) * 2);
    int one_status_chance = std::min(40, 15 + (level_index - 1) * 4);

    for (int h = 0; h < data.height; ++h) {
        for (int w = 0; w < data.width; ++w) {
            if (h == 2 && w == 2) continue;
            int roll = std::rand() % 100;
            int count = 0;
            if (roll < two_status_chance) count = 2;
            else if (roll < one_status_chance) count = 1;

            for (int c = 0; c < count; ++c) {
                int st_roll = std::rand() % 4;
                IStatus* st = nullptr;
                if (st_roll == 0) st = new SlowStatus(1);
                else if (st_roll == 1) st = new OverloadStatus();
                else if (st_roll == 2) st = new BurnStatus(2, 10);
                else st = new ItemGiverStatus(std::rand() % 3);

                data.cell_statuses.push_back({h, w, st});
            }
        }
    }

    Robot* player = existing_player ? existing_player : create_player(initial_player_ability);
    data.starting_units.push_back({player, 2, 2});

    HealAbility heal;
    TeleportAbility teleport;

    int next_id = 1;
    Robot* ally = new Robot(next_id++, UnitTeam::kFriendTeam, std::max(1, level_index - 1));
    ally->add_or_upgrade_ability(heal);
    data.starting_units.push_back({ally, 3, 4});

    int enemy_count = 2 + level_index;
    int enemy_rank = level_index;
    for (int i = 0; i < enemy_count; ++i) {
        Robot* enemy = new Robot(next_id++, UnitTeam::kEnemyTeam, enemy_rank);
        if (std::rand() % 2 == 0) enemy->add_or_upgrade_ability(heal);
        else enemy->add_or_upgrade_ability(teleport);

        int eh = 6 + (std::rand() % (data.height - 10));
        int ew = 6 + (std::rand() % (data.width - 10));
        data.starting_units.push_back({enemy, eh, ew});
    }

    int spawn_cd = std::max(2, 6 - level_index);
    Factory* factory = new Factory(next_id++, UnitTeam::kEnemyTeam, spawn_cd);
    data.starting_units.push_back({factory, 18, 18});

    data.next_id = next_id;
    return data;
}