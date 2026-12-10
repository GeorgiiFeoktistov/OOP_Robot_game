#include "combat_unit.hpp"

CombatUnit::CombatUnit(int id, int max_hp, UnitTeam team, int dmg,
                       int max_sta, int rank, int max_xp)
    : Unit(id, max_hp, team), dmg_(dmg), sta_(max_sta), max_sta_(max_sta)
    , rank_(rank), xp_(0), max_xp_(max_xp)
{}

CombatUnit::~CombatUnit() {
    clear_statuses();
}

int CombatUnit::get_dmg() const {
    return dmg_ + temp_dmg_bonus_;
}

int CombatUnit::get_base_dmg() const {
    return dmg_;
}

int CombatUnit::get_temp_dmg() const {
    return temp_dmg_bonus_;
}

int CombatUnit::get_sta() const {
    return sta_;
}

int CombatUnit::get_max_sta() const {
    return max_sta_;
}

int CombatUnit::get_rank() const {
    return rank_;
}

int CombatUnit::get_xp() const {
    return xp_;
}

int CombatUnit::get_max_xp() const {
    return max_xp_;
}

void CombatUnit::changed_dmg(int diff) {
    dmg_ = std::max(0, dmg_ + diff);
}

void CombatUnit::add_temp_dmg(int bonus) {
    temp_dmg_bonus_ += bonus;
}

void CombatUnit::changed_sta(int diff) {
    sta_ += diff;
    sta_ = std::max(0, std::min(sta_, max_sta_));
}

void CombatUnit::reset_sta() {
    sta_ = max_sta_;
}

void CombatUnit::changed_xp(int diff) {
    xp_ += diff;
    while (xp_ >= max_xp_) {
        xp_ -= max_xp_;
        this->rank_up();
    }
}

void CombatUnit::changed_hp(int diff) {
    if (diff < 0) {
        int incoming_dmg = -diff;
        for (auto* st : statuses_) {
            if (!st->is_expired() && st->get_type() == StatusType::kShield) {
                incoming_dmg = st->absorb_damage(incoming_dmg);
            }
        }
        diff = -incoming_dmg;
    }
    Unit::changed_hp(diff);
}

void CombatUnit::restore_combat_state(int hp, int max_hp, int dmg, int temp_dmg,
                                      int sta, int max_sta, int rank, int xp, int max_xp) {
    set_hp_raw(hp, max_hp);
    dmg_ = std::max(0, dmg);
    temp_dmg_bonus_ = std::max(0, temp_dmg);
    max_sta_ = std::max(1, max_sta);
    sta_ = std::max(0, std::min(sta, max_sta_));
    rank_ = std::max(1, rank);
    max_xp_ = std::max(1, max_xp);
    xp_ = std::max(0, std::min(xp, max_xp_ - 1));
}

void CombatUnit::set_abilities(const std::vector<AbilityStats>& abilities) {
    abilities_ = abilities;
}

void CombatUnit::add_status(IStatus* status) {
    if (!status) return;

    status->on_apply(*this);
    if (status->is_expired()) {
        delete status;
        return;
    }

    for (auto* existing : statuses_) {
        if (!existing->is_expired() && existing->get_type() == status->get_type()) {
            existing->add_value(status->get_value());
            delete status;
            return;
        }
    }

    statuses_.push_back(status);
}

bool CombatUnit::can_move() const {
    for (auto* st : statuses_) {
        if (!st->is_expired() && !st->can_move()) return false;
    }
    return true;
}

bool CombatUnit::try_consume_ability_permission() {
    for (auto* st : statuses_) {
        if (!st->is_expired() && !st->on_try_use_ability()) {
            return false;
        }
    }
    return true;
}

int CombatUnit::get_shield_value() const {
    for (auto* st : statuses_) {
        if (!st->is_expired() && st->get_type() == StatusType::kShield) {
            return st->get_value();
        }
    }
    return 0;
}

void CombatUnit::process_turn_end_statuses() {
    temp_dmg_bonus_ = 0;
    for (auto* st : statuses_) {
        if (!st->is_expired()) {
            st->on_turn_end(*this);
        }
    }

    std::vector<IStatus*> active;
    for (auto* st : statuses_) {
        if (st->is_expired()) {
            delete st;
        } else {
            active.push_back(st);
        }
    }
    statuses_ = active;
}

void CombatUnit::clear_statuses() {
    for (auto* st : statuses_) {
        delete st;
    }
    statuses_.clear();
}

const std::vector<IStatus*>& CombatUnit::get_statuses() const {
    return statuses_;
}

bool CombatUnit::has_ability(AbilityType type) const {
    for (const auto& ab : abilities_) {
        if (ab.type == type) return true;
    }
    return false;
}

void CombatUnit::add_or_upgrade_ability(const IAbility& ability_impl) {
    for (auto& ab : abilities_) {
        if (ab.type == ability_impl.get_type()) {
            ability_impl.upgrade_stats(ab);
            return;
        }
    }
    abilities_.push_back(ability_impl.get_initial_stats());
}

const std::vector<AbilityStats>& CombatUnit::get_abilities() const {
    return abilities_;
}

const AbilityStats* CombatUnit::get_ability_stats(AbilityType type) const {
    for (const auto& ab : abilities_) {
        if (ab.type == type) return &ab;
    }
    return nullptr;
}

GameAction CombatUnit::interaction(Unit& other) const {
    if (&other != this) {
        return {GameActionType::kAttackAction, -get_dmg()};
    }
    return {GameActionType::kNoAction};
}