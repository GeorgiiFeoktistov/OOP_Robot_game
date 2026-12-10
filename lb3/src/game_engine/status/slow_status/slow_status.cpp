#include "slow_status.hpp"

SlowStatus::SlowStatus(int turns) : turns_(turns) {}

StatusType SlowStatus::get_type() const {
    return StatusType::kSlow;
}

int SlowStatus::get_value() const {
    return turns_;
}

void SlowStatus::add_value(int val) {
    turns_ += val;
}

bool SlowStatus::is_expired() const {
    return turns_ <= 0;
}

void SlowStatus::on_apply(CombatUnit&) {}

void SlowStatus::on_turn_end(CombatUnit&) {
    turns_--;
}

bool SlowStatus::can_move() const {
    return false;
}

bool SlowStatus::on_try_use_ability() {
    return true;
}

int SlowStatus::absorb_damage(int dmg) {
    return dmg;
}

IStatus* SlowStatus::clone() const {
    return new SlowStatus(turns_);
}