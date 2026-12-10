#pragma once

#include "level_builder.hpp"
#include <string>
#include <vector>

#include <filesystem>
#include <algorithm>

class FixedLevelStrategy {
private:
    std::vector<std::string> level_files_;

    void scan_directory(const std::string& levels_dir);

public:
    explicit FixedLevelStrategy(const std::string& levels_dir = "levels");

    bool has_next_level(int next_level_index) const;
    LevelData generate_level(int level_index, Robot* existing_player, int initial_player_ability) const;
};