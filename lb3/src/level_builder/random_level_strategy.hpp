#pragma once

#include "level_builder.hpp"

template <int LevelCount>
class RandomLevelStrategy {
public:
    bool has_next_level(int next_level_index) const {
        return next_level_index >= 1 && next_level_index <= LevelCount;
    }

    LevelData generate_level(int level_index, Robot* existing_player, int initial_player_ability) const {
        return StandardLevelBuilder::build_random_level(level_index, existing_player, initial_player_ability);
    }
};