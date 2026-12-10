#pragma once

#include <unordered_map>
#include <string>
#include <vector>
#include <optional>
#include <utility>

enum class UserCommand {
    kMoveUp,
    kMoveDown,
    kMoveLeft,
    kMoveRight,
    kUseAbility,
    kUseItem,
    kSwitchHighlight,
    kEndTurn,
    kSaveGame,
    kLoadGame,
    kQuit,
    kUnknown
};

class InputManager {
private:
    std::string config_path_;
    std::unordered_map<char, UserCommand> key_bindings_;
    bool used_default_bindings_ = false;

    void load_default_bindings();
    static const std::vector<std::pair<std::string, UserCommand>>& command_table();

public:
    explicit InputManager(const std::string& config_path = "controls.cfg");

    bool load_from_file(const std::string& path);
    bool save_to_file() const;
    void reset_to_defaults();
    bool is_using_defaults() const;

    std::vector<std::pair<std::string, char>> get_current_bindings() const;
    bool rebind_command(int index, char new_key);

    UserCommand get_command() const;
    std::optional<int> read_int() const;
    std::optional<std::pair<int, int>> read_coords() const;
    std::optional<std::string> read_string() const;
};