#include "save_manager.hpp"
#include "../game_engine/field/field.hpp"
#include <fstream>
#include <filesystem>
#include <algorithm>
#include <unordered_set>

SaveManager::SaveManager(const std::string& saves_dir)
    : saves_dir_(saves_dir)
{}

bool SaveManager::is_valid_save_name(const std::string& name) const {
    if (name.empty()) return false;
    for (char c : name) {
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|') {
            return false;
        }
    }
    return name != "." && name != "..";
}

std::string SaveManager::build_path(const std::string& save_name) const {
    namespace fs = std::filesystem;
    return (fs::path(saves_dir_) / (save_name + ".sav")).string();
}

std::vector<std::string> SaveManager::list_saves() const {
    namespace fs = std::filesystem;
    std::vector<std::string> names;

    if (!fs::exists(saves_dir_) || !fs::is_directory(saves_dir_)) {
        return names;
    }

    for (const auto& entry : fs::directory_iterator(saves_dir_)) {
        if (entry.is_regular_file() && entry.path().extension() == ".sav") {
            names.push_back(entry.path().stem().string());
        }
    }

    std::sort(names.begin(), names.end());
    return names;
}

bool SaveManager::validate_snapshot(const GameSnapshot& snap, std::string& error_msg) const {
    if (snap.game_mode < 1 || snap.game_mode > 3) {
        error_msg = "Некорректный режим игры в файле сохранения.";
        return false;
    }
    if (snap.current_level < 1 || snap.current_player_rank < 1 || snap.next_id < 1) {
        error_msg = "Некорректные метаданные уровня.";
        return false;
    }
    if (snap.initial_player_ability < 0 || snap.initial_player_ability > 3) {
        error_msg = "Некорректная начальная способность.";
        return false;
    }
    if (snap.field_height < field_specifications::kMinSize ||
        snap.field_height > field_specifications::kMaxSize ||
        snap.field_width < field_specifications::kMinSize ||
        snap.field_width > field_specifications::kMaxSize) {
        error_msg = "Размеры поля вне допустимого диапазона.";
        return false;
    }
    if (static_cast<int>(snap.fog_explored.size()) != snap.field_height * snap.field_width) {
        error_msg = "Размер карты тумана войны не совпадает с размером поля.";
        return false;
    }

    for (const auto& [h, w] : snap.walls) {
        if (h < 0 || h >= snap.field_height || w < 0 || w >= snap.field_width) {
            error_msg = "Координаты стены выходят за границы поля.";
            return false;
        }
    }

    for (const auto& cs : snap.cell_statuses) {
        if (cs.h < 0 || cs.h >= snap.field_height || cs.w < 0 || cs.w >= snap.field_width ||
            cs.type < 0 || cs.type > 4) {
            error_msg = "Некорректный статус клетки.";
            return false;
        }
    }

    bool has_player = false;
    std::unordered_set<int> seen_ids;
    for (const auto& u : snap.units) {
        if (u.id < 0 || seen_ids.count(u.id) > 0) {
            error_msg = "Дублирующийся или некорректный ID юнита.";
            return false;
        }
        seen_ids.insert(u.id);

        if (u.team < 0 || u.team > 1 || u.hp <= 0 || u.hp > u.max_hp || u.max_hp <= 0) {
            error_msg = "Некорректные характеристики здоровья или команды юнита.";
            return false;
        }

        int size = u.is_factory ? 2 : 1;
        if (u.h < 0 || u.h + size > snap.field_height || u.w < 0 || u.w + size > snap.field_width) {
            error_msg = "Координаты юнита выходят за границы поля.";
            return false;
        }

        if (!u.is_factory) {
            if (u.rank < 1 || u.sta < 0 || u.sta > u.max_sta || u.max_sta <= 0 ||
                u.xp < 0 || u.max_xp <= 0) {
                error_msg = "Некорректные боевые характеристики робота.";
                return false;
            }
            if (u.id == 0) has_player = true;
        } else {
            if (u.turns_to_action < 1 || u.current_turns < 0) {
                error_msg = "Некорректные параметры завода.";
                return false;
            }
        }
    }

    if (!has_player) {
        error_msg = "В сохранении отсутствует робот игрока.";
        return false;
    }

    return true;
}

bool SaveManager::save(const std::string& save_name, const GameSnapshot& snap, std::string& error_msg) const {
    if (!is_valid_save_name(save_name)) {
        error_msg = "Недопустимое имя сохранения.";
        return false;
    }

    if (!validate_snapshot(snap, error_msg)) {
        return false;
    }

    namespace fs = std::filesystem;
    std::error_code ec;
    fs::create_directories(saves_dir_, ec);
    if (ec) {
        error_msg = "Не удалось создать папку для сохранений: " + saves_dir_;
        return false;
    }

    std::string path = build_path(save_name);
    std::ofstream file(path);
    if (!file.is_open()) {
        error_msg = "Не удалось открыть файл для записи: " + path;
        return false;
    }

    file << "ROBOT_SAVE_V1\n";
    file << snap.game_mode << " " << snap.current_level << " "
         << snap.current_player_rank << " " << snap.initial_player_ability << " "
         << snap.next_id << "\n";
    file << snap.field_height << " " << snap.field_width << "\n";

    file << snap.walls.size() << "\n";
    for (const auto& [h, w] : snap.walls) {
        file << h << " " << w << "\n";
    }

    file << snap.cell_statuses.size() << "\n";
    for (const auto& cs : snap.cell_statuses) {
        file << cs.h << " " << cs.w << " " << cs.type << " " << cs.value << "\n";
    }

    for (size_t i = 0; i < snap.fog_explored.size(); ++i) {
        file << (snap.fog_explored[i] ? 1 : 0) << (i + 1 == snap.fog_explored.size() ? "\n" : " ");
    }

    file << snap.units.size() << "\n";
    for (const auto& u : snap.units) {
        file << (u.is_factory ? 1 : 0) << " " << u.id << " " << u.team << " "
             << u.h << " " << u.w << " " << u.hp << " " << u.max_hp << "\n";
        if (u.is_factory) {
            file << u.turns_to_action << " " << u.current_turns << "\n";
        } else {
            file << u.dmg << " " << u.temp_dmg << " " << u.sta << " " << u.max_sta << " "
                 << u.rank << " " << u.xp << " " << u.max_xp << "\n";

            file << u.abilities.size() << "\n";
            for (const auto& ab : u.abilities) {
                file << static_cast<int>(ab.type) << " " << ab.level << " "
                     << ab.radius << " " << ab.power << " " << ab.energy_cost << "\n";
            }

            file << u.statuses.size() << "\n";
            for (const auto& st : u.statuses) {
                file << st.type << " " << st.value << "\n";
            }

            file << u.inventory.size() << "\n";
            for (const auto& item : u.inventory) {
                file << static_cast<int>(item.type) << " " << item.value << "\n";
            }
        }
    }

    if (!file.good()) {
        error_msg = "Ошибка записи в файл: " + path;
        return false;
    }

    return true;
}

std::optional<GameSnapshot> SaveManager::load(const std::string& save_name, std::string& error_msg) const {
    if (!is_valid_save_name(save_name)) {
        error_msg = "Недопустимое имя сохранения.";
        return std::nullopt;
    }

    std::string path = build_path(save_name);
    std::ifstream file(path);
    if (!file.is_open()) {
        error_msg = "Файл сохранения не найден: " + path;
        return std::nullopt;
    }

    std::string header;
    if (!(file >> header) || header != "ROBOT_SAVE_V1") {
        error_msg = "Некорректный формат файла сохранения.";
        return std::nullopt;
    }

    GameSnapshot snap;
    if (!(file >> snap.game_mode >> snap.current_level >> snap.current_player_rank
               >> snap.initial_player_ability >> snap.next_id)) {
        error_msg = "Ошибка чтения заголовка сохранения.";
        return std::nullopt;
    }

    if (!(file >> snap.field_height >> snap.field_width)) {
        error_msg = "Ошибка чтения размеров поля.";
        return std::nullopt;
    }

    size_t wall_count = 0;
    if (!(file >> wall_count) || wall_count > 6400) {
        error_msg = "Некорректное количество стен.";
        return std::nullopt;
    }
    snap.walls.resize(wall_count);
    for (size_t i = 0; i < wall_count; ++i) {
        if (!(file >> snap.walls[i].first >> snap.walls[i].second)) {
            error_msg = "Ошибка чтения координат стен.";
            return std::nullopt;
        }
    }

    size_t cs_count = 0;
    if (!(file >> cs_count) || cs_count > 12800) {
        error_msg = "Некорректное количество статусов клеток.";
        return std::nullopt;
    }
    snap.cell_statuses.resize(cs_count);
    for (size_t i = 0; i < cs_count; ++i) {
        if (!(file >> snap.cell_statuses[i].h >> snap.cell_statuses[i].w
                   >> snap.cell_statuses[i].type >> snap.cell_statuses[i].value)) {
            error_msg = "Ошибка чтения статусов клеток.";
            return std::nullopt;
        }
    }

    int fog_size = snap.field_height * snap.field_width;
    if (fog_size <= 0 || fog_size > 6400) {
        error_msg = "Некорректный размер поля.";
        return std::nullopt;
    }
    snap.fog_explored.resize(fog_size, false);
    for (int i = 0; i < fog_size; ++i) {
        int val = 0;
        if (!(file >> val) || (val != 0 && val != 1)) {
            error_msg = "Ошибка чтения тумана войны.";
            return std::nullopt;
        }
        snap.fog_explored[i] = (val == 1);
    }

    size_t unit_count = 0;
    if (!(file >> unit_count) || unit_count == 0 || unit_count > 1000) {
        error_msg = "Некорректное количество юнитов.";
        return std::nullopt;
    }
    snap.units.resize(unit_count);

    for (size_t i = 0; i < unit_count; ++i) {
        UnitSnapshot& u = snap.units[i];
        int is_fac = 0;
        if (!(file >> is_fac >> u.id >> u.team >> u.h >> u.w >> u.hp >> u.max_hp) ||
            (is_fac != 0 && is_fac != 1)) {
            error_msg = "Ошибка чтения базовых данных юнита.";
            return std::nullopt;
        }
        u.is_factory = (is_fac == 1);

        if (u.is_factory) {
            if (!(file >> u.turns_to_action >> u.current_turns)) {
                error_msg = "Ошибка чтения данных завода.";
                return std::nullopt;
            }
        } else {
            if (!(file >> u.dmg >> u.temp_dmg >> u.sta >> u.max_sta >> u.rank >> u.xp >> u.max_xp)) {
                error_msg = "Ошибка чтения характеристик робота.";
                return std::nullopt;
            }

            size_t ab_count = 0;
            if (!(file >> ab_count) || ab_count > 10) {
                error_msg = "Некорректное количество способностей.";
                return std::nullopt;
            }
            u.abilities.resize(ab_count);
            for (size_t j = 0; j < ab_count; ++j) {
                int ab_type = 0;
                if (!(file >> ab_type >> u.abilities[j].level >> u.abilities[j].radius
                           >> u.abilities[j].power >> u.abilities[j].energy_cost) ||
                    ab_type < 0 || ab_type > 3) {
                    error_msg = "Ошибка чтения способностей.";
                    return std::nullopt;
                }
                u.abilities[j].type = static_cast<AbilityType>(ab_type);
            }

            size_t st_count = 0;
            if (!(file >> st_count) || st_count > 20) {
                error_msg = "Некорректное количество статусов.";
                return std::nullopt;
            }
            u.statuses.resize(st_count);
            for (size_t j = 0; j < st_count; ++j) {
                if (!(file >> u.statuses[j].type >> u.statuses[j].value) ||
                    u.statuses[j].type < 0 || u.statuses[j].type > 4) {
                    error_msg = "Ошибка чтения статусов юнита.";
                    return std::nullopt;
                }
            }

            size_t item_count = 0;
            if (!(file >> item_count) || item_count > 100) {
                error_msg = "Некорректное количество предметов.";
                return std::nullopt;
            }
            u.inventory.resize(item_count);
            for (size_t j = 0; j < item_count; ++j) {
                int item_type = 0;
                if (!(file >> item_type >> u.inventory[j].value) ||
                    item_type < 0 || item_type > 2) {
                    error_msg = "Ошибка чтения инвентаря.";
                    return std::nullopt;
                }
                u.inventory[j].type = static_cast<ItemType>(item_type);
            }
        }
    }

    if (!validate_snapshot(snap, error_msg)) {
        return std::nullopt;
    }

    return snap;
}