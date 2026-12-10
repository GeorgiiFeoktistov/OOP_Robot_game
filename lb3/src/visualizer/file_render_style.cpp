#include "file_render_style.hpp"
#include <fstream>
#include <sstream>

FileRenderStyle::FileRenderStyle(const std::string& config_path) {
    loaded_ = load_from_file(config_path);
}

std::string FileRenderStyle::mode_to_key(HighlightMode mode) {
    switch (mode) {
        case HighlightMode::kNormal:       return "NORMAL";
        case HighlightMode::kEnemies:      return "ENEMIES";
        case HighlightMode::kObstacles:    return "OBSTACLES";
        case HighlightMode::kCellStatuses: return "CELL_STATUSES";
        default:                           return "NORMAL";
    }
}

std::string FileRenderStyle::cell_to_entity_key(const CellRenderData& cell) {
    if (!cell.is_explored) return "FOG";

    switch (cell.entity) {
        case RenderEntityType::kPlayer:   return "PLAYER";
        case RenderEntityType::kEnemy:    return "ENEMY";
        case RenderEntityType::kFriend:   return "FRIEND";
        case RenderEntityType::kFactory:  return "FACTORY";
        case RenderEntityType::kObstacle: return "OBSTACLE";
        case RenderEntityType::kEmpty:
            return (cell.has_status && cell.is_visible) ? "STATUS" : "EMPTY";
        default:
            return "EMPTY";
    }
}

std::string FileRenderStyle::parse_color(const std::string& color_name) {
    if (color_name == "DEFAULT")       return "";
    if (color_name == "RED")           return "\x1B[1;31m";
    if (color_name == "GREEN")         return "\x1B[1;32m";
    if (color_name == "YELLOW")        return "\x1B[1;33m";
    if (color_name == "BLUE")          return "\x1B[1;34m";
    if (color_name == "MAGENTA")       return "\x1B[1;35m";
    if (color_name == "CYAN")          return "\x1B[1;36m";
    if (color_name == "WHITE")         return "\x1B[1;37m";
    if (color_name == "HIGHLIGHT")     return "\x1B[1;33;41m";
    if (color_name == "CYAN_BG")       return "\x1B[1;30;46m";
    if (color_name == "MAGENTA_BG")    return "\x1B[1;37;45m";
    return "";
}

bool FileRenderStyle::load_from_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) return false;

    std::unordered_map<std::string, CellStyle> parsed;
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string mode_str;
        if (!(iss >> mode_str) || mode_str[0] == '#') continue;

        std::string entity_str;
        std::string sym_str;
        std::string color_str;
        if (!(iss >> entity_str >> sym_str >> color_str) || sym_str.size() != 1) {
            return false;
        }

        parsed[mode_str + ":" + entity_str] = {sym_str[0], parse_color(color_str)};
    }

    if (parsed.empty()) return false;

    styles_ = std::move(parsed);
    return true;
}

bool FileRenderStyle::is_loaded() const {
    return loaded_;
}

CellStyle FileRenderStyle::resolve(const CellRenderData& cell, HighlightMode mode) const {
    std::string entity_key = cell_to_entity_key(cell);

    auto it = styles_.find(mode_to_key(mode) + ":" + entity_key);
    if (it != styles_.end()) {
        return it->second;
    }

    it = styles_.find("NORMAL:" + entity_key);
    if (it != styles_.end()) {
        return it->second;
    }

    return fallback_.resolve(cell, mode);
}