#pragma once

#include "../combat_unit.hpp"
#include "../../../item/item.hpp"
#include <vector>

namespace robot_specifications {
    inline constexpr int kMaxHp = 100;
    inline constexpr int kHpPerRank = 20;
    inline constexpr int kMaxXp = 100;
    inline constexpr int kXpPerKill = 50;
    inline constexpr int kXpPerRank = 25;
    inline constexpr int kDmg = 25;
    inline constexpr int kDmgPerRank = 5;
    inline constexpr int kMaxSta = 100;
    inline constexpr int kMoveStaCost = 20;
    inline constexpr int kInteractStaCost = 40;
    inline constexpr int kTurnStaRegen = 60;
    inline constexpr int kVisionRadius = 6;
}

class Robot : public CombatUnit {
private:
    std::vector<Item> inventory_;
    int vision_radius_;

protected:
    void rank_up() override;

public:
    Robot(int id, UnitTeam team, int rank);
    ~Robot() override = default;

    int get_vision_radius() const;

    void add_item(ItemType type);
    bool use_item(int index);
    void set_inventory(const std::vector<Item>& items);
    const std::vector<Item>& get_inventory() const;

    GameAction interaction(Unit& other) const override;
    int get_xp_reward() const override;
};