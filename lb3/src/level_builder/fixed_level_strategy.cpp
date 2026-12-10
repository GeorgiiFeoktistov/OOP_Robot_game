#include "fixed_level_strategy.hpp"
#include <fstream>
#include <stdexcept>

void FixedLevelStrategy::scan_directory(const std::string& levels_dir) {
    namespace fs = std::filesystem;

    if (!fs::exists(levels_dir) || !fs::is_directory(levels_dir)) {
        return;
    }

    for (const auto& entry : fs::directory_iterator(levels_dir)) {
        if (entry.is_regular_file() && entry.path().extension() == ".txt") {
            level_files_.push_back(entry.path().string());
        }
    }

    std::sort(level_files_.begin(), level_files_.end());
}

FixedLevelStrategy::FixedLevelStrategy(const std::string& levels_dir) {
    scan_directory(levels_dir);
}

bool FixedLevelStrategy::has_next_level(int next_level_index) const {
    return next_level_index >= 1 && next_level_index <= static_cast<int>(level_files_.size());
}

LevelData FixedLevelStrategy::generate_level(int level_index, Robot* existing_player, int initial_player_ability) const {
    if (!has_next_level(level_index)) {
        throw std::out_of_range("Индекс фиксированного уровня вне диапазона");
    }

    const std::string& path = level_files_[level_index - 1];
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("Не удалось открыть файл уровня: " + path);
    }

    LevelData data;
    if (!(file >> data.height >> data.width)) {
        throw std::runtime_error("Некорректный заголовок файла уровня: " + path);
    }

    int player_h = 2;
    int player_w = 2;
    int next_id = 1;

    HealAbility heal;
    TeleportAbility teleport;

    std::string tag;
    while (file >> tag) {
        if (tag == "PLAYER") {
            file >> player_h >> player_w;

        } else if (tag == "WALL") {
            int h, w;
            file >> h >> w;

            data.walls.push_back({h, w});

        } else if (tag == "STATUS") {
            int h, w, type, val;
            file >> h >> w >> type >> val;

            IStatus* st = nullptr;

            if (type == 0) st = new SlowStatus(val);
            else if (type == 1) st = new OverloadStatus();
            else if (type == 2) st = new BurnStatus(val, 10);
            else st = new ItemGiverStatus(val);

            data.cell_statuses.push_back({h, w, st});

        } else if (tag == "ENEMY") {
            int h, w, rank, ab;
            file >> h >> w >> rank >> ab;

            Robot* enemy = new Robot(next_id++, UnitTeam::kEnemyTeam, rank);

            if (ab == 0) enemy->add_or_upgrade_ability(heal);
            else enemy->add_or_upgrade_ability(teleport);

            data.starting_units.push_back({enemy, h, w});

        } else if (tag == "ALLY") {
            int h, w, rank;
            file >> h >> w >> rank;

            Robot* ally = new Robot(next_id++, UnitTeam::kFriendTeam, rank);
            ally->add_or_upgrade_ability(heal);

            data.starting_units.push_back({ally, h, w});

        } else if (tag == "FACTORY") {
            int h, w, cd;
            file >> h >> w >> cd;
            
            Factory* factory = new Factory(next_id++, UnitTeam::kEnemyTeam, cd);
            data.starting_units.push_back({factory, h, w});
        }
    }

    Robot* player = existing_player ? existing_player : StandardLevelBuilder::create_player(initial_player_ability);
    data.starting_units.insert(data.starting_units.begin(), {player, player_h, player_w});
    data.next_id = next_id;
    return data;
}