#include "shield_status.hpp"

ShieldStatus::ShieldStatus(int capacity) : capacity_(std::max(0, capacity)) {}

StatusType ShieldStatus::get_type() const {
    return StatusType::kShield;
}

int ShieldStatus::get_value() const {
    return capacity_;
}

void ShieldStatus::add_value(int val) {
    capacity_ += val;
}

bool ShieldStatus::is_expired() const {
    return capacity_ <= 0;
}

void ShieldStatus::on_apply(CombatUnit&) {}

void ShieldStatus::on_turn_end(CombatUnit&) {}

bool ShieldStatus::can_move() const {
    return true;
}

bool ShieldStatus::on_try_use_ability() {
    return true;
}

int ShieldStatus::absorb_damage(int dmg) {
    if (dmg <= 0) return dmg;
    if (dmg > capacity_) {
        int diff = dmg - capacity_;
        capacity_ = 0;
        return diff;
    } else {
        capacity_ -= dmg;
        return 0;
    }
}

IStatus* ShieldStatus::clone() const {
    return new ShieldStatus(capacity_);
}