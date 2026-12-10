#pragma once

#include "../game_action.hpp"
#include <utility>
#include <algorithm>

enum class UnitTeam {
    kFriendTeam,
    kEnemyTeam,
};

class Unit {
protected:
    int id_;

    int hp_;
    int max_hp_;

    int SizeH_ = 1;
    int SizeW_ = 1;

    UnitTeam team_;

public:
    Unit(int id, int max_hp, UnitTeam team);
    virtual ~Unit() = default;

    int get_id() const;

    int get_hp() const;
    int get_max_hp() const;
    virtual int get_size_h() const;
    virtual int get_size_w() const;
    UnitTeam get_team() const;

    virtual void changed_hp(int diff);
    void set_hp_raw(int hp, int max_hp);
    virtual int get_xp_reward() const;
    bool is_enemy(const Unit& other) const;
};