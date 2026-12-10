#include "local_view.hpp"

LocalView::LocalView(const IVisionProvider& vis, int unit_id, int rad) 
    : vision_(vis)
    , unit_id_(unit_id)
    , vision_radius_(rad)
{
    std::pair<int, int> coords = vision_.get_coords(unit_id_);
    h_ = coords.first;
    w_ = coords.second;
}

int LocalView::get_my_id() const {
    return unit_id_;
}

std::pair<int, int> LocalView::get_my_coords() const {
    return {h_, w_};
}

int LocalView::get_my_hp() const {
    return vision_.get_unit_hp(unit_id_);
}

int LocalView::get_my_max_hp() const {
    return vision_.get_unit_max_hp(unit_id_);
}

int LocalView::get_my_sta() const {
    return vision_.get_unit_sta(unit_id_);
}

bool LocalView::can_i_move() const {
    return vision_.can_unit_move(unit_id_);
}

std::vector<ViewAbilityInfo> LocalView::get_my_abilities() const {
    return vision_.get_unit_abilities(unit_id_);
}

bool LocalView::valid_coords(int h, int w) const {
    int diff_h = h_ - h;
    int diff_w = w_ - w;
    return (diff_h * diff_h + diff_w * diff_w <= vision_radius_ * vision_radius_);
}

bool LocalView::is_passable(int h, int w) const {
    if (valid_coords(h, w)) return vision_.is_passable(h, w);
    return false;
}

bool LocalView::is_occupied(int h, int w) const {
    if (valid_coords(h, w)) return vision_.is_occupied(h, w);
    return false;
}

std::vector<std::pair<int, int>> LocalView::get_visible_enemies() const {
    return vision_.get_visible_enemies(unit_id_, vision_radius_);
}

std::vector<std::pair<int, int>> LocalView::get_visible_friends() const {
    return vision_.get_visible_friends(unit_id_, vision_radius_);
}