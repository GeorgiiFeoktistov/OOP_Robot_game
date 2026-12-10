#include "overload_status.hpp"

OverloadStatus::OverloadStatus() : active_(true) {}

StatusType OverloadStatus::get_type() const {
    return StatusType::kOverload;
}

int OverloadStatus::get_value() const {
    return active_ ? 1 : 0;
}

void OverloadStatus::add_value(int) {
    active_ = true;
}

bool OverloadStatus::is_expired() const {
    return !active_;
}

void OverloadStatus::on_apply(CombatUnit&) {}

void OverloadStatus::on_turn_end(CombatUnit&) {}

bool OverloadStatus::can_move() const {
    return true;
}

bool OverloadStatus::on_try_use_ability() {
    if (active_) {
        active_ = false;
        return false;
    }
    return true;
}

int OverloadStatus::absorb_damage(int dmg) {
    return dmg;
}

IStatus* OverloadStatus::clone() const {
    return new OverloadStatus();
}