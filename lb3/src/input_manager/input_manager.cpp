#include "input_manager.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_set>
#include <limits>

const std::vector<std::pair<std::string, UserCommand>>& InputManager::command_table() {
    static const std::vector<std::pair<std::string, UserCommand>> kTable = {
        {"MOVE_UP", UserCommand::kMoveUp},
        {"MOVE_DOWN", UserCommand::kMoveDown},
        {"MOVE_LEFT", UserCommand::kMoveLeft},
        {"MOVE_RIGHT", UserCommand::kMoveRight},
        {"USE_ABILITY", UserCommand::kUseAbility},
        {"USE_ITEM", UserCommand::kUseItem},
        {"SWITCH_HIGHLIGHT", UserCommand::kSwitchHighlight},
        {"END_TURN", UserCommand::kEndTurn},
        {"SAVE_GAME", UserCommand::kSaveGame},
        {"LOAD_GAME", UserCommand::kLoadGame},
        {"QUIT", UserCommand::kQuit}
    };
    return kTable;
}

void InputManager::load_default_bindings() {
    key_bindings_.clear();
    key_bindings_['w'] = UserCommand::kMoveUp;
    key_bindings_['s'] = UserCommand::kMoveDown;
    key_bindings_['a'] = UserCommand::kMoveLeft;
    key_bindings_['d'] = UserCommand::kMoveRight;
    key_bindings_['e'] = UserCommand::kUseAbility;
    key_bindings_['i'] = UserCommand::kUseItem;
    key_bindings_['v'] = UserCommand::kSwitchHighlight;
    key_bindings_['f'] = UserCommand::kEndTurn;
    key_bindings_['k'] = UserCommand::kSaveGame;
    key_bindings_['l'] = UserCommand::kLoadGame;
    key_bindings_['q'] = UserCommand::kQuit;
}

InputManager::InputManager(const std::string& config_path)
    : config_path_(config_path)
{
    if (!load_from_file(config_path_)) {
        load_default_bindings();
        used_default_bindings_ = true;
    }
}

bool InputManager::load_from_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;

    std::unordered_map<std::string, UserCommand> name_to_cmd;
    for (const auto& [name, cmd] : command_table()) {
        name_to_cmd[name] = cmd;
    }

    std::unordered_map<char, UserCommand> temp_bindings;
    std::unordered_set<UserCommand> assigned_commands;

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string cmd_name;
        if (!(iss >> cmd_name)) continue;

        std::string key_token;
        std::string extra;
        if (!(iss >> key_token) || key_token.size() != 1 || (iss >> extra)) {
            return false;
        }

        auto it = name_to_cmd.find(cmd_name);
        if (it == name_to_cmd.end()) return false;

        char key = key_token[0];
        UserCommand cmd = it->second;

        if (temp_bindings.count(key) > 0 || assigned_commands.count(cmd) > 0) {
            return false;
        }

        temp_bindings[key] = cmd;
        assigned_commands.insert(cmd);
    }

    if (assigned_commands.size() != name_to_cmd.size()) {
        return false;
    }

    key_bindings_ = temp_bindings;
    config_path_ = path;
    used_default_bindings_ = false;
    return true;
}

bool InputManager::save_to_file() const {
    std::ofstream file(config_path_);
    if (!file.is_open()) return false;

    for (const auto& [name, key] : get_current_bindings()) {
        file << name << " " << key << "\n";
    }
    return file.good();
}

void InputManager::reset_to_defaults() {
    load_default_bindings();
    used_default_bindings_ = true;
}

bool InputManager::is_using_defaults() const {
    return used_default_bindings_;
}

std::vector<std::pair<std::string, char>> InputManager::get_current_bindings() const {
    std::vector<std::pair<std::string, char>> result;
    for (const auto& [name, cmd] : command_table()) {
        char bound_key = '?';
        for (const auto& [k, c] : key_bindings_) {
            if (c == cmd) {
                bound_key = k;
                break;
            }
        }
        result.push_back({name, bound_key});
    }
    return result;
}

bool InputManager::rebind_command(int index, char new_key) {
    const auto& table = command_table();
    if (index < 0 || index >= static_cast<int>(table.size())) return false;

    UserCommand target_cmd = table[index].second;

    auto it = key_bindings_.find(new_key);
    if (it != key_bindings_.end() && it->second != target_cmd) {
        return false;
    }

    for (auto map_it = key_bindings_.begin(); map_it != key_bindings_.end(); ++map_it) {
        if (map_it->second == target_cmd) {
            key_bindings_.erase(map_it);
            break;
        }
    }

    key_bindings_[new_key] = target_cmd;
    used_default_bindings_ = false;
    return true;
}

UserCommand InputManager::get_command() const {
    char key;
    if (!(std::cin >> key)) return UserCommand::kQuit;

    auto it = key_bindings_.find(key);
    if (it != key_bindings_.end()) {
        return it->second;
    }
    return UserCommand::kUnknown;
}

std::optional<int> InputManager::read_int() const {
    int val = 0;
    if (!(std::cin >> val)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return val;
}

std::optional<std::pair<int, int>> InputManager::read_coords() const {
    int h = 0;
    int w = 0;
    if (!(std::cin >> h >> w)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return std::make_pair(h, w);
}

std::optional<std::string> InputManager::read_string() const {
    std::string str;
    if (!(std::cin >> str)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return str;
}