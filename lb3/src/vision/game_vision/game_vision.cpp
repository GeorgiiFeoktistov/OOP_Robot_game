#include "game_vision.hpp"

GameVision::GameVision(const GameEngine& engine, FogOfWar& fog)
    : field_(engine.get_field())
    , units_(engine.get_units())
    , fog_of_war_(fog)
{
    fog_of_war_.update(field_.get_height(), field_.get_width());
}

void GameVision::update_player_vision(int player_id, int radius) {
    int height = field_.get_height();
    int width = field_.get_width();

    for (int h = 0; h < height; h++) {
        for (int w = 0; w < width; w++) {
            fog_of_war_.visible[w + h * width] = false;
        }
    }

    auto [unit_h, unit_w] = field_.get_coords(player_id);
    if (unit_h == -1 && unit_w == -1) return;

    int start_h = std::max(0, unit_h - radius);
    int end_h = std::min(field_.get_height() - 1, unit_h + radius);
    int start_w = std::max(0, unit_w - radius);
    int end_w = std::min(field_.get_width() - 1, unit_w + radius);

    int r_square = radius * radius;

    for (int h = start_h; h <= end_h; h++) {
        int diff_h = h - unit_h;
        int h_square = diff_h * diff_h;

        for (int w = start_w; w <= end_w; w++) {
            int diff_w = w - unit_w;
            if (h_square + diff_w * diff_w <= r_square) {
                int index = w + h * width;
                fog_of_war_.visible[index] = true;
                fog_of_war_.explored[index] = true;
            }
        }
    }
}

std::pair<int, int> GameVision::get_coords(int id) const {
    return field_.get_coords(id);
}

bool GameVision::is_passable(int h, int w) const {
    return field_.is_passable(h, w);
}

bool GameVision::is_occupied(int h, int w) const {
    return field_.is_occupied(h, w);
}

int GameVision::get_unit_hp(int id) const {
    return units_.at(id)->get_hp();
}

int GameVision::get_unit_max_hp(int id) const {
    return units_.at(id)->get_max_hp();
}

int GameVision::get_unit_sta(int id) const {
    const CombatUnit* cu = dynamic_cast<const CombatUnit*>(units_.at(id));
    return cu ? cu->get_sta() : 0;
}

bool GameVision::can_unit_move(int id) const {
    const CombatUnit* cu = dynamic_cast<const CombatUnit*>(units_.at(id));
    return cu ? cu->can_move() : false;
}

std::vector<ViewAbilityInfo> GameVision::get_unit_abilities(int id) const {
    std::vector<ViewAbilityInfo> result;
    const CombatUnit* cu = dynamic_cast<const CombatUnit*>(units_.at(id));
    if (cu) {
        for (const auto& ab : cu->get_abilities()) {
            result.push_back({ab.type, ab.radius, ab.energy_cost});
        }
    }
    return result;
}

const Unit& GameVision::get_unit(int id) const {
    return *units_.at(id);
}

std::vector<std::pair<int, int>> GameVision::get_visible_by_alliance(int id, int radius, bool enemies) const {
    const Unit& unit = get_unit(id);
    auto [unit_h, unit_w] = field_.get_coords(id);
    if (unit_h == -1 && unit_w == -1) return {};

    std::vector<std::pair<int, int>> res;
    int start_h = std::max(0, unit_h - radius);
    int end_h = std::min(field_.get_height() - 1, unit_h + radius);
    int start_w = std::max(0, unit_w - radius);
    int end_w = std::min(field_.get_width() - 1, unit_w + radius);
    int r_square = radius * radius;

    for (int h = start_h; h <= end_h; h++) {
        int diff_h = h - unit_h;
        int h_square = diff_h * diff_h;

        for (int w = start_w; w <= end_w; w++) {
            if (h == unit_h && w == unit_w) continue;
            int diff_w = w - unit_w;
            if (h_square + diff_w * diff_w > r_square) continue;

            if (field_.is_occupied(h, w)) {
                const Unit& other = get_unit(field_.get_id_unit(h, w));
                if (unit.is_enemy(other) == enemies) {
                    res.push_back({h, w});
                }
            }
        }
    }
    return res;
}

std::vector<std::pair<int, int>> GameVision::get_visible_enemies(int id, int radius) const {
    return get_visible_by_alliance(id, radius, true);
}

std::vector<std::pair<int, int>> GameVision::get_visible_friends(int id, int radius) const {
    return get_visible_by_alliance(id, radius, false);
}

LocalView GameVision::create_local_view(int unit_id) const {
    return LocalView(*this, unit_id);
}