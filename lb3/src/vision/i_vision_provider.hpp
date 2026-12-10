#pragma once

#include "../game_engine/ability/i_ability.hpp"
#include <vector>
#include <utility>

class LocalView;

struct ViewAbilityInfo {
    AbilityType type;
    int radius;
    int energy_cost;
};

class IVisionProvider {
public:
    virtual ~IVisionProvider() = default;
    virtual LocalView create_local_view(int unit_id) const = 0;

    virtual std::pair<int, int> get_coords(int id) const = 0;
    virtual bool is_passable(int h, int w) const = 0;
    virtual bool is_occupied(int h, int w) const = 0;
    virtual int get_unit_hp(int id) const = 0;
    virtual int get_unit_max_hp(int id) const = 0;
    virtual int get_unit_sta(int id) const = 0;
    virtual bool can_unit_move(int id) const = 0;
    virtual std::vector<ViewAbilityInfo> get_unit_abilities(int id) const = 0;
    virtual std::vector<std::pair<int, int>> get_visible_enemies(int id, int radius) const = 0;
    virtual std::vector<std::pair<int, int>> get_visible_friends(int id, int radius) const = 0;
};