#pragma once

#include "../unit.hpp"
#include "../../status/i_status.hpp"
#include "../../ability/i_ability.hpp"
#include <vector>

class CombatUnit : public Unit {
protected:
    int dmg_;
    int temp_dmg_bonus_ = 0;
    int sta_;
    int max_sta_;

    int rank_;
    int xp_;
    int max_xp_;

    std::vector<IStatus*> statuses_;
    std::vector<AbilityStats> abilities_;

    virtual void rank_up() = 0;

public:
    CombatUnit(int id, int max_hp, UnitTeam team, int dmg,
               int max_sta, int rank, int max_xp);

    ~CombatUnit() override;

    int get_dmg() const;
    int get_base_dmg() const;
    int get_temp_dmg() const;
    int get_sta() const;
    int get_max_sta() const;
    int get_rank() const;
    int get_xp() const;
    int get_max_xp() const;

    void changed_dmg(int diff);
    void add_temp_dmg(int bonus);
    void changed_sta(int diff);
    void reset_sta();
    void changed_xp(int diff);
    void changed_hp(int diff) override;

    void restore_combat_state(int hp, int max_hp, int dmg, int temp_dmg,
                              int sta, int max_sta, int rank, int xp, int max_xp);
    void set_abilities(const std::vector<AbilityStats>& abilities);

    void add_status(IStatus* status);
    bool can_move() const;
    bool try_consume_ability_permission();
    int get_shield_value() const;
    void process_turn_end_statuses();
    void clear_statuses();
    const std::vector<IStatus*>& get_statuses() const;

    bool has_ability(AbilityType type) const;
    void add_or_upgrade_ability(const IAbility& ability_impl);
    const std::vector<AbilityStats>& get_abilities() const;
    const AbilityStats* get_ability_stats(AbilityType type) const;

    virtual GameAction interaction(Unit& other) const;
};