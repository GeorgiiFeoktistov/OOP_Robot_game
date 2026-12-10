#pragma once

#include <string>
#include <vector>

enum class RenderEntityType {
    kFog,
    kEmpty,
    kObstacle,
    kPlayer,
    kEnemy,
    kFriend,
    kFactory
};

enum class HighlightMode {
    kNormal,
    kEnemies,
    kObstacles,
    kCellStatuses
};

struct CellRenderData {
    RenderEntityType entity = RenderEntityType::kEmpty;
    bool is_visible = false;
    bool is_explored = false;
    bool has_status = false;
    bool is_highlighted = false;
};

struct PlayerHudData {
    bool is_alive = true;
    int h = 0;
    int w = 0;
    int hp = 0;
    int max_hp = 0;
    int dmg = 0;
    int sta = 0;
    int max_sta = 0;
    int rank = 1;
    int xp = 0;
    int max_xp = 0;
    int shield = 0;
    std::vector<std::string> abilities;
    std::vector<std::string> statuses;
    std::vector<std::string> items;
};