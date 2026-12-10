#pragma once

#include "game_snapshot.hpp"
#include <string>
#include <vector>
#include <optional>

class SaveManager {
private:
    std::string saves_dir_;

    bool is_valid_save_name(const std::string& name) const;
    std::string build_path(const std::string& save_name) const;
    bool validate_snapshot(const GameSnapshot& snap, std::string& error_msg) const;

public:
    explicit SaveManager(const std::string& saves_dir = "saves");

    std::vector<std::string> list_saves() const;
    bool save(const std::string& save_name, const GameSnapshot& snap, std::string& error_msg) const;
    std::optional<GameSnapshot> load(const std::string& save_name, std::string& error_msg) const;
};