#pragma once

#include "../i_status.hpp"
#include "../../unit/combat_unit/robot/robot.hpp"

class ItemGiverStatus : public IStatus {
private:
    int item_type_;
    bool consumed_;

public:
    explicit ItemGiverStatus(int item_type = 0);
    ~ItemGiverStatus() override = default;

    StatusType get_type() const override;
    int get_value() const override;
    void add_value(int val) override;
    bool is_expired() const override;
    void on_apply(CombatUnit& unit) override;
    void on_turn_end(CombatUnit& unit) override;
    bool can_move() const override;
    bool on_try_use_ability() override;
    int absorb_damage(int dmg) override;
    IStatus* clone() const override;
};