#pragma once

#include "../i_status.hpp"

class ShieldStatus : public IStatus {
private:
    int capacity_;

public:
    explicit ShieldStatus(int capacity);
    ~ShieldStatus() override = default;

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