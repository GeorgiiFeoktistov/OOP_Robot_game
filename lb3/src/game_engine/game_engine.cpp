#include "game_engine.hpp"

bool GameEngine::spawn_unit(Unit* unit_ptr, int t_h, int t_w, int new_id) {
    Unit& unit = *unit_ptr;
    int uid = unit.get_id();

    if (field_.add_unit(uid, unit.get_size_h(), unit.get_size_w(), t_h, t_w)) {
        units_[uid] = unit_ptr;
        event_queue_.push({EventType::kUnitSpawned, uid, -1, 0, t_h, t_w});
    } else {
        event_queue_.push({EventType::kSpawnError, uid, -1, 0, t_h, t_w});
        delete unit_ptr;
        return false;
    }

    if (new_id != -1) next_id_ = new_id + 1;
    return true;
}

GameEngine::GameEngine(LevelData& data, EventQueue& event_queue)
    : field_(data.height, data.width)
    , event_queue_(event_queue)
    , next_id_(data.next_id)
{
    ability_registry_[AbilityType::kSplashAttack] = new SplashAttackAbility();
    ability_registry_[AbilityType::kRangedAttack] = new RangedAttackAbility();
    ability_registry_[AbilityType::kHeal]         = new HealAbility();
    ability_registry_[AbilityType::kTeleport]     = new TeleportAbility();

    for (auto& wall : data.walls) {
        field_.set_passability(wall.first, wall.second, false);
    }

    for (auto& cs : data.cell_statuses) {
        field_.add_cell_status(cs.h, cs.w, cs.status);
    }

    for (auto& info : data.starting_units) {
        Unit& unit = *info.unit;
        if (field_.add_unit(unit.get_id(), unit.get_size_h(), unit.get_size_w(), info.h, info.w)) {
            units_[unit.get_id()] = info.unit;
            event_queue_.push({EventType::kUnitSpawned, unit.get_id(), -1, 0, info.h, info.w});
        } else {
            event_queue_.push({EventType::kSpawnError, unit.get_id(), -1, 0, info.h, info.w});
            delete info.unit;
        }
    }
}

GameEngine::~GameEngine() {
    for (auto& pair : units_) {
        delete pair.second;
    }
    for (auto& pair : ability_registry_) {
        delete pair.second;
    }
}

void GameEngine::apply_cell_statuses_to_unit(CombatUnit& unit, int h, int w) {
    if (!field_.has_cell_status(h, w)) return;

    std::vector<IStatus*> triggered = field_.trigger_cell_statuses(h, w);
    for (auto* st : triggered) {
        StatusType st_type = st->get_type();
        unit.add_status(st);

        event_queue_.push({
            EventType::kCellStatusTriggered, unit.get_id(),
            -1, static_cast<int>(st_type), h, w
        });

        if (st_type == StatusType::kItemGiver && unit.get_id() == 0) {
            event_queue_.push({EventType::kItemReceived, unit.get_id()});
        }
    }
}

void GameEngine::cleanup_dead_units() {
    std::vector<int> dead_ids;
    for (const auto& [id, unit_ptr] : units_) {
        if (unit_ptr->get_hp() <= 0) {
            dead_ids.push_back(id);
        }
    }

    for (int id : dead_ids) {
        auto it = units_.find(id);
        if (it != units_.end()) {
            field_.remove_unit(id, it->second->get_size_h(), it->second->get_size_w());
            delete it->second;
            units_.erase(it);
        }
    }
}

const Field& GameEngine::get_field() const {
    return field_;
}

const std::unordered_map<int, Unit*>& GameEngine::get_units() const {
    return units_;
}

const std::unordered_map<AbilityType, IAbility*>& GameEngine::get_ability_registry() const {
    return ability_registry_;
}

bool GameEngine::is_unit_alive(int id) const {
    auto it = units_.find(id);
    return it != units_.end() && it->second->get_hp() > 0;
}

bool GameEngine::has_enemies_alive() const {
    for (const auto& [id, unit_ptr] : units_) {
        if (unit_ptr->get_team() == UnitTeam::kEnemyTeam && unit_ptr->get_hp() > 0) {
            return true;
        }
    }
    return false;
}

void GameEngine::end_round_maintenance() {
    for (auto& [id, unit_ptr] : units_) {
        CombatUnit* cu = dynamic_cast<CombatUnit*>(unit_ptr);
        if (cu) {
            cu->changed_sta(robot_specifications::kTurnStaRegen);
            cu->process_turn_end_statuses();

            if (cu->get_hp() <= 0) {
                event_queue_.push({EventType::kUnitDied, -1, cu->get_id()});
            }
        }
    }
    cleanup_dead_units();
}

bool GameEngine::execute_attack_action(CombatUnit& unit, Unit& other, int dmg) {
    int unit_id = unit.get_id();
    int other_id = other.get_id();

    other.changed_hp(dmg);
    event_queue_.push({EventType::kAttacked, unit_id, other_id, -dmg});

    if (other.get_hp() == 0) {
        event_queue_.push({EventType::kUnitDied, unit_id, other_id});

        int xp = other.get_xp_reward();
        int rank_before = unit.get_rank();
        unit.changed_xp(xp);
        event_queue_.push({EventType::kXpReceived, unit_id, -1, xp});

        if (rank_before != unit.get_rank()) {
            event_queue_.push({EventType::kLevelUpAvailable, unit_id, -1, unit.get_rank()});
        }
    }
    return true;
}

bool GameEngine::execute_heal_action(CombatUnit& unit, Unit& other, int hp) {
    other.changed_hp(hp);
    event_queue_.push({EventType::kHealed, unit.get_id(), other.get_id(), hp});
    return true;
}

bool GameEngine::execute_bump(CombatUnit& unit, int t_h, int t_w) {
    if (!field_.is_passable(t_h, t_w)) {
        event_queue_.push({EventType::kMoveError, unit.get_id(), -1, 0, t_h, t_w});
        return false;
    }

    if (field_.is_occupied(t_h, t_w)) {
        if (unit.get_sta() < robot_specifications::kInteractStaCost) {
            event_queue_.push({EventType::kMoveError, unit.get_id(), -1, 0, t_h, t_w});
            return false;
        }

        int id_other = field_.get_id_unit(t_h, t_w);
        auto it = units_.find(id_other);
        if (it == units_.end()) {
            event_queue_.push({EventType::kUnknownId, unit.get_id(), id_other, 0, t_h, t_w});
            return false;
        }

        Unit& other = *it->second;
        GameAction act = unit.interaction(other);

        switch (act.type_) {
            case GameActionType::kAttackAction:
                unit.changed_sta(-robot_specifications::kInteractStaCost);
                return execute_attack_action(unit, other, act.data_);
            case GameActionType::kHealAction:
                unit.changed_sta(-robot_specifications::kInteractStaCost);
                return execute_heal_action(unit, other, act.data_);
            default:
                event_queue_.push({EventType::kUnknownGameAction, unit.get_id(), id_other, 0, t_h, t_w});
                return false;
        }
    } else {
        if (!unit.can_move() || unit.get_sta() < robot_specifications::kMoveStaCost) {
            event_queue_.push({EventType::kMoveError, unit.get_id(), -1, 0, t_h, t_w});
            return false;
        }

        if (field_.move_unit(unit.get_id(), unit.get_size_h(), unit.get_size_w(), t_h, t_w)) {
            unit.changed_sta(-robot_specifications::kMoveStaCost);
            event_queue_.push({EventType::kUnitMoved, unit.get_id(), -1, 0, t_h, t_w});
            apply_cell_statuses_to_unit(unit, t_h, t_w);
            return true;
        }
        return false;
    }
}

bool GameEngine::execute_factory_process(BuildingUnit& unit) {
    int id = unit.get_id();
    auto [h0, w0] = field_.get_coords(id);

    int size_h = unit.get_size_h();
    int size_w = unit.get_size_w();

    int start_h = std::max(0, h0 - 1);
    int end_h = std::min(field_.get_height() - 1, h0 + size_h);
    int start_w = std::max(0, w0 - 1);
    int end_w = std::min(field_.get_width() - 1, w0 + size_w);

    for (int h = start_h; h <= end_h; h++) {
        for (int w = start_w; w <= end_w; w++) {
            if (h >= h0 && h < h0 + size_h && w >= w0 && w < w0 + size_w) continue;
            if (!field_.is_passable(h, w) || field_.is_occupied(h, w)) continue;

            int new_id = next_id_++;
            Robot* robot = new Robot(new_id, unit.get_team(), 1);
            if (std::rand() % 2 == 0) {
                robot->add_or_upgrade_ability(*ability_registry_[AbilityType::kHeal]);
            } else {
                robot->add_or_upgrade_ability(*ability_registry_[AbilityType::kTeleport]);
            }
            return spawn_unit(robot, h, w);
        }
    }
    return false;
}

bool GameEngine::execute_building_process(BuildingUnit& unit) {
    unit.tick();
    if (unit.check()) {
        GameAction act = unit.get_action();
        if (act.type_ == GameActionType::kSpawnUnit) {
            return execute_factory_process(unit);
        }
    }
    return true;
}

bool GameEngine::execute_use_ability(CombatUnit& unit, AbilityType type, int t_h, int t_w) {
    const AbilityStats* stats = unit.get_ability_stats(type);
    if (!stats) {
        event_queue_.push({EventType::kAbilityError, unit.get_id()});
        return false;
    }

    if (unit.get_sta() < stats->energy_cost) {
        event_queue_.push({EventType::kAbilityError, unit.get_id()});
        return false;
    }

    if (!unit.try_consume_ability_permission()) {
        unit.changed_sta(-stats->energy_cost);
        
        event_queue_.push({
            EventType::kStatusExpired, unit.get_id(),
            -1, static_cast<int>(StatusType::kOverload)
        });
        return false;
    }

    IAbility* impl = ability_registry_.at(type);
    bool ok = impl->use(unit, *stats, t_h, t_w, field_, units_, event_queue_);

    if (ok && type == AbilityType::kTeleport) {
        apply_cell_statuses_to_unit(unit, t_h, t_w);
    }

    for (const auto& [id, target_ptr] : units_) {
        if (id != unit.get_id() && target_ptr->get_hp() <= 0) {
            event_queue_.push({EventType::kUnitDied, unit.get_id(), id});
            int xp = target_ptr->get_xp_reward();
            int rank_before = unit.get_rank();
            unit.changed_xp(xp);
            event_queue_.push({EventType::kXpReceived, unit.get_id(), -1, xp});
            if (rank_before != unit.get_rank()) {
                event_queue_.push({EventType::kLevelUpAvailable, unit.get_id(), -1, unit.get_rank()});
            }
        }
    }
    return ok;
}

bool GameEngine::execute_use_item(Robot& robot, int item_idx) {
    if (robot.use_item(item_idx)) {
        event_queue_.push({EventType::kItemUsed, robot.get_id(), -1, item_idx});
        return true;
    }
    return false;
}

bool GameEngine::execute_choose_upgrade(CombatUnit& unit, AbilityType type) {
    auto it = ability_registry_.find(type);
    if (it == ability_registry_.end()) return false;
    unit.add_or_upgrade_ability(*it->second);
    event_queue_.push({EventType::kUpgradeApplied, unit.get_id(), -1, static_cast<int>(type)});
    return true;
}

bool GameEngine::execute(ActionCommand& cmd) {
    if (cmd.type_ == ActionCommandType::kEndTurn || cmd.type_ == ActionCommandType::kNone) {
        return true;
    }

    auto it = units_.find(cmd.id_actor);
    if (it == units_.end()) {
        event_queue_.push({
            EventType::kUnknownId, cmd.id_actor, -1, 0, cmd.target_h_, cmd.target_w_
        });
        return false;
    }

    Unit* actor = it->second;
    bool res = false;

    switch (cmd.type_) {
        case ActionCommandType::kBump: {
            CombatUnit* cu = dynamic_cast<CombatUnit*>(actor);
            if (cu) res = execute_bump(*cu, cmd.target_h_, cmd.target_w_);
            break;
        }
        case ActionCommandType::kUseAbility: {
            CombatUnit* cu = dynamic_cast<CombatUnit*>(actor);
            if (cu) res = execute_use_ability(
                *cu, static_cast<AbilityType>(cmd.data_), cmd.target_h_, cmd.target_w_
            );
            break;
        }
        case ActionCommandType::kBuildingProcess: {
            BuildingUnit* bu = dynamic_cast<BuildingUnit*>(actor);
            if (bu) res = execute_building_process(*bu);
            break;
        }
        case ActionCommandType::kUseItem: {
            Robot* rb = dynamic_cast<Robot*>(actor);
            if (rb) res = execute_use_item(*rb, cmd.data_);
            break;
        }
        case ActionCommandType::kChooseUpgrade: {
            CombatUnit* cu = dynamic_cast<CombatUnit*>(actor);
            if (cu) res = execute_choose_upgrade(*cu, static_cast<AbilityType>(cmd.data_));
            break;
        }
        default:
            event_queue_.push({EventType::kUnknownActionCommand, cmd.id_actor});
            break;
    }

    cleanup_dead_units();
    return res;
}

Robot* GameEngine::extract_player() {
    auto it = units_.find(0);
    if (it == units_.end()) return nullptr;

    Robot* player = dynamic_cast<Robot*>(it->second);
    if (!player) return nullptr;

    field_.remove_unit(0, player->get_size_h(), player->get_size_w());
    units_.erase(it);
    return player;
}

int GameEngine::get_next_id() const {
    return next_id_;
}
