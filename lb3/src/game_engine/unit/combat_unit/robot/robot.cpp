#include "robot.hpp"

namespace rs = robot_specifications;

Robot::Robot(int id, UnitTeam team, int rank)
    : CombatUnit(
        id,
        rs::kMaxHp + rs::kHpPerRank * (rank - 1),
        team,
        rs::kDmg + rs::kDmgPerRank * (rank - 1),
        rs::kMaxSta,
        rank,
        rs::kMaxXp * rank
      )
    , vision_radius_(rs::kVisionRadius)
{}

void Robot::rank_up() {
    rank_++;
    max_hp_ = rs::kMaxHp + rs::kHpPerRank * (rank_ - 1);
    hp_ = max_hp_;
    max_xp_ = rs::kMaxXp * rank_;
    dmg_ = rs::kDmg + rs::kDmgPerRank * (rank_ - 1);
    max_sta_ = rs::kMaxSta;
    sta_ = max_sta_;
}

int Robot::get_vision_radius() const {
    return vision_radius_;
}

void Robot::add_item(ItemType type) {
    if (id_ != 0) return;
    int val = 0;
    if (type == ItemType::kHealthPotion) val = 40;
    else if (type == ItemType::kEnergyDrink) val = 50;
    else if (type == ItemType::kAttackBooster) val = 15;
    inventory_.push_back({type, val});
}

bool Robot::use_item(int index) {
    if (index < 0 || index >= static_cast<int>(inventory_.size())) return false;
    Item item = inventory_[index];
    switch (item.type) {
        case ItemType::kHealthPotion:
            changed_hp(item.value);
            break;
        case ItemType::kEnergyDrink:
            changed_sta(item.value);
            break;
        case ItemType::kAttackBooster:
            add_temp_dmg(item.value);
            break;
    }
    inventory_.erase(inventory_.begin() + index);
    return true;
}

void Robot::set_inventory(const std::vector<Item>& items) {
    if (id_ != 0) return;
    inventory_ = items;
}

const std::vector<Item>& Robot::get_inventory() const {
    return inventory_;
}

int Robot::get_xp_reward() const {
    return rs::kXpPerKill + rs::kXpPerRank * (rank_ - 1);
}

GameAction Robot::interaction(Unit& other) const {
    if (&other == this) return {GameActionType::kNoAction};

    if (!is_enemy(other)) {
        Robot* friend_bot = dynamic_cast<Robot*>(&other);
        if (friend_bot) {
            return {GameActionType::kHealAction, get_dmg()};
        }
        return {GameActionType::kNoAction};
    } else {
        return CombatUnit::interaction(other);
    }
}