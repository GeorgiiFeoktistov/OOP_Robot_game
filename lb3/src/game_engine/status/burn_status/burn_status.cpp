#include "burn_status.hpp"

BurnStatus::BurnStatus(int turns, int dmg) : turns_(turns), dmg_per_turn_(std::abs(dmg)) {}

StatusType BurnStatus::get_type() const {
    return StatusType::kBurn;
}

int BurnStatus::get_value() const {
    return turns_;
}

void BurnStatus::add_value(int val) {
    turns_ += val;
}

bool BurnStatus::is_expired() const {
    return turns_ <= 0;
}

void BurnStatus::on_apply(CombatUnit&) {}

void BurnStatus::on_turn_end(CombatUnit& unit) {
    if (turns_ > 0) {
        unit.changed_hp(-dmg_per_turn_);
        turns_--;
    }
}

bool BurnStatus::can_move() const {
    return true;
}

bool BurnStatus::on_try_use_ability() {
    return true;
}

int BurnStatus::absorb_damage(int dmg) {
    return dmg;
}

IStatus* BurnStatus::clone() const {
    return new BurnStatus(turns_, dmg_per_turn_);
}