#include "unit.hpp"

Unit::Unit(int id, int max_hp, UnitTeam team)
    : id_(id)
    , hp_(max_hp)
    , max_hp_(max_hp)
    , team_(team)
{}

int Unit::get_id() const {
    return id_;
}

int Unit::get_hp() const {
    return hp_;
}

int Unit::get_max_hp() const {
    return max_hp_;
}

int Unit::get_size_h() const {
    return SizeH_;
}

int Unit::get_size_w() const {
    return SizeW_;
}

UnitTeam Unit::get_team() const {
    return team_;
}

void Unit::changed_hp(int diff) {
    hp_ += diff;
    hp_ = std::max(0, std::min(hp_, max_hp_));
}

void Unit::set_hp_raw(int hp, int max_hp) {
    max_hp_ = std::max(1, max_hp);
    hp_ = std::max(0, std::min(hp, max_hp_));
}

int Unit::get_xp_reward() const {
    return 0;
}

bool Unit::is_enemy(const Unit& other) const {
    return team_ != other.team_;
}