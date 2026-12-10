#include "item_giver_status.hpp"

ItemGiverStatus::ItemGiverStatus(int item_type) : item_type_(item_type), consumed_(false) {}

StatusType ItemGiverStatus::get_type() const {
    return StatusType::kItemGiver;
}

int ItemGiverStatus::get_value() const {
    return item_type_;
}

void ItemGiverStatus::add_value(int) {}

bool ItemGiverStatus::is_expired() const {
    return consumed_;
}

void ItemGiverStatus::on_apply(CombatUnit& unit) {
    if (unit.get_id() == 0) {
        Robot* player = dynamic_cast<Robot*>(&unit);
        if (player) {
            player->add_item(static_cast<ItemType>(item_type_ % 3));
        }
    }
    consumed_ = true;
}

void ItemGiverStatus::on_turn_end(CombatUnit&) {
    consumed_ = true;
}

bool ItemGiverStatus::can_move() const {
    return true;
}

bool ItemGiverStatus::on_try_use_ability() {
    return true;
}

int ItemGiverStatus::absorb_damage(int dmg) {
    return dmg;
}

IStatus* ItemGiverStatus::clone() const {
    return new ItemGiverStatus(item_type_);
}