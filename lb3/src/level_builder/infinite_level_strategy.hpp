#pragma once

#include "level_builder.hpp"

class InfiniteLevelStrategy {
public:
    bool has_next_level(int) const {
        return true;
    }

    LevelData generate_level(int level_index, Robot* existing_player, int initial_player_ability) const {
        return StandardLevelBuilder::build_random_level(level_index, existing_player, initial_player_ability);
    }
};