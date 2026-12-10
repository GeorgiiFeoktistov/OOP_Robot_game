#pragma once

#include "../i_vision_provider.hpp"

class LocalView {
private:
    const IVisionProvider& vision_;
    int unit_id_;
    int vision_radius_;
    int h_;
    int w_;

public:
    LocalView(const IVisionProvider& vis, int unit_id, int rad = 6);

    int get_my_id() const;
    std::pair<int, int> get_my_coords() const;
    int get_my_hp() const;
    int get_my_max_hp() const;
    int get_my_sta() const;
    bool can_i_move() const;
    std::vector<ViewAbilityInfo> get_my_abilities() const;

    bool valid_coords(int h, int w) const;
    bool is_passable(int h, int w) const;
    bool is_occupied(int h, int w) const;

    std::vector<std::pair<int, int>> get_visible_enemies() const;
    std::vector<std::pair<int, int>> get_visible_friends() const;
};