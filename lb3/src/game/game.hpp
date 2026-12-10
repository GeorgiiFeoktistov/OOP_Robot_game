#pragma once

#include "../event_queue/event_queue.hpp"
#include "../game_engine/game_engine.hpp"
#include "../vision/fog_of_war/fog_of_war.hpp"
#include "../vision/game_vision/game_vision.hpp"
#include "../vision/view_builder/view_builder.hpp"
#include "../controller_manager/controller_manager.hpp"
#include "../save_manager/game_snapshot.hpp"
#include "../logger/i_logger.hpp"

enum class GameResult {
    kVictory = 0,
    kDefeat = 1,
    kExitToMenu = 2,
    kInProgress = 3
};

template <typename LevelStrategy>
class Game {
private:
    LevelStrategy level_strategy_;

    int initial_player_ability_ = 0;
    int current_level_ = 1;
    int current_player_rank_ = 1;
    bool clear_statuses_on_transition_ = true;
    GameResult result_ = GameResult::kInProgress;

    ILogger* logger_ = nullptr;

    EventQueue event_queue_;
    ControllerManager* controller_manager_ = nullptr;
    GameEngine* engine_ = nullptr;
    FogOfWar* fog_of_war_ = nullptr;
    GameVision* game_vision_ = nullptr;
    ViewBuilder* view_builder_ = nullptr;

    void cleanup_level() {
        delete view_builder_;
        delete game_vision_;
        delete fog_of_war_;
        delete engine_;
        delete controller_manager_;

        view_builder_ = nullptr;
        game_vision_ = nullptr;
        fog_of_war_ = nullptr;
        engine_ = nullptr;
        controller_manager_ = nullptr;
        event_queue_ = EventQueue();
    }

    IStatus* create_status_from_snapshot(int type, int value) const {
        if (type == static_cast<int>(StatusType::kSlow)) return new SlowStatus(value);
        if (type == static_cast<int>(StatusType::kOverload)) return new OverloadStatus();
        if (type == static_cast<int>(StatusType::kBurn)) return new BurnStatus(value, 10);
        if (type == static_cast<int>(StatusType::kShield)) return new ShieldStatus(value);
        return new ItemGiverStatus(value);
    }

    void init_level(int level_idx, Robot* carried_player) {
        cleanup_level();

        LevelData data = level_strategy_.generate_level(level_idx, carried_player, initial_player_ability_);

        controller_manager_ = new ControllerManager();
        engine_ = new GameEngine(data, event_queue_);
        fog_of_war_ = new FogOfWar(data.height, data.width);
        game_vision_ = new GameVision(*engine_, *fog_of_war_);
        view_builder_ = new ViewBuilder(*engine_, *fog_of_war_);

        event_queue_.subscribe(controller_manager_);
        if (logger_) {
            event_queue_.subscribe(logger_);
        }

        for (const auto& [id, unit_ptr] : engine_->get_units()) {
            if (id == 0) {
                controller_manager_->assign_behavior(id, BehaviorType::kPlayer);
                const Robot* player = static_cast<const Robot*>(unit_ptr);
                current_player_rank_ = player->get_rank();
            } else if (dynamic_cast<const Factory*>(unit_ptr)) {
                controller_manager_->assign_behavior(id, BehaviorType::kFactory);
            } else {
                controller_manager_->assign_behavior(id, BehaviorType::kRobot);
            }
        }

        event_queue_.dispatch();
        controller_manager_->start_new_round();
    }

    void transition_to_next_level() {
        Robot* player = engine_->extract_player();
        if (player) {
            player->reset_sta();
            if (clear_statuses_on_transition_) {
                player->clear_statuses();
            }
        }
        current_level_++;
        if (logger_) {
            logger_->log(LogLevel::kGameInfo, "Переход на уровень " + std::to_string(current_level_));
        }
        init_level(current_level_, player);
    }

    void check_state_transitions() {
        if (!engine_->is_unit_alive(0)) {
            result_ = GameResult::kDefeat;
            return;
        }

        if (!engine_->has_enemies_alive()) {
            if (level_strategy_.has_next_level(current_level_ + 1)) {
                transition_to_next_level();
            } else {
                result_ = GameResult::kVictory;
            }
        }
    }

public:
    explicit Game(int initial_player_ability = 0,
                  ILogger* logger = nullptr,
                  LevelStrategy strategy = LevelStrategy())
        : level_strategy_(std::move(strategy))
        , initial_player_ability_(initial_player_ability)
        , logger_(logger)
    {}

    ~Game() {
        cleanup_level();
    }

    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    void start() {
        result_ = GameResult::kInProgress;
        current_level_ = 1;
        init_level(current_level_, nullptr);
    }

    bool is_finished() const {
        return result_ != GameResult::kInProgress;
    }

    GameResult get_result() const {
        return result_;
    }

    bool has_pending_level_up() const {
        if (!engine_ || !engine_->is_unit_alive(0)) return false;
        const Robot* player = static_cast<const Robot*>(engine_->get_units().at(0));
        return current_player_rank_ < player->get_rank();
    }

    int get_next_upgrade_rank() const {
        return current_player_rank_ + 1;
    }

    bool is_player_turn() const {
        if (is_finished() || !controller_manager_) return false;
        return controller_manager_->is_player_turn();
    }

    std::pair<int, int> get_player_coords() const {
        if (!engine_) return {-1, -1};
        return engine_->get_field().get_coords(0);
    }

    bool apply_player_command(ActionCommand cmd) {
        if (is_finished() || !engine_ || !controller_manager_) return false;

        bool ok = false;
        if (cmd.type_ == ActionCommandType::kChooseUpgrade) {
            ok = engine_->execute(cmd);
            if (ok) current_player_rank_++;
        } else {
            ok = controller_manager_->execute_player_command(cmd, *engine_);
        }

        event_queue_.dispatch();
        check_state_transitions();
        return ok;
    }

    void step_ai() {
        if (is_finished() || !engine_ || !controller_manager_) return;

        if (controller_manager_->has_pending_actors()) {
            controller_manager_->do_ai_step(*game_vision_, *engine_);
            event_queue_.dispatch();
            check_state_transitions();
        } else {
            engine_->end_round_maintenance();
            event_queue_.dispatch();
            check_state_transitions();
            if (!is_finished()) {
                controller_manager_->start_new_round();
            }
        }
    }

    GameSnapshot create_snapshot(int game_mode) const {
        GameSnapshot snap;
        snap.game_mode = game_mode;
        snap.current_level = current_level_;
        snap.current_player_rank = current_player_rank_;
        snap.initial_player_ability = initial_player_ability_;
        snap.next_id = engine_->get_next_id();

        const Field& field = engine_->get_field();
        snap.field_height = field.get_height();
        snap.field_width = field.get_width();
        snap.fog_explored = fog_of_war_->explored;

        for (int h = 0; h < snap.field_height; ++h) {
            for (int w = 0; w < snap.field_width; ++w) {
                if (!field.is_passable(h, w)) {
                    snap.walls.push_back({h, w});
                }
                for (auto* st : field.get_cell_statuses(h, w)) {
                    snap.cell_statuses.push_back({h, w, static_cast<int>(st->get_type()), st->get_value()});
                }
            }
        }

        for (const auto& [id, unit_ptr] : engine_->get_units()) {
            UnitSnapshot u;
            u.id = id;
            u.team = static_cast<int>(unit_ptr->get_team());
            auto [uh, uw] = field.get_coords(id);
            u.h = uh;
            u.w = uw;
            u.hp = unit_ptr->get_hp();
            u.max_hp = unit_ptr->get_max_hp();

            if (const Factory* fac = dynamic_cast<const Factory*>(unit_ptr)) {
                u.is_factory = true;
                u.turns_to_action = fac->get_turns_to_action();
                u.current_turns = fac->get_current_turns();
            } else if (const Robot* bot = dynamic_cast<const Robot*>(unit_ptr)) {
                u.is_factory = false;
                u.dmg = bot->get_base_dmg();
                u.temp_dmg = bot->get_temp_dmg();
                u.sta = bot->get_sta();
                u.max_sta = bot->get_max_sta();
                u.rank = bot->get_rank();
                u.xp = bot->get_xp();
                u.max_xp = bot->get_max_xp();
                u.abilities = bot->get_abilities();
                u.inventory = bot->get_inventory();

                for (auto* st : bot->get_statuses()) {
                    if (!st->is_expired()) {
                        u.statuses.push_back({static_cast<int>(st->get_type()), st->get_value()});
                    }
                }
            }
            snap.units.push_back(u);
        }

        return snap;
    }

    void restore_from_snapshot(const GameSnapshot& snap) {
        cleanup_level();

        result_ = GameResult::kInProgress;
        current_level_ = snap.current_level;
        current_player_rank_ = snap.current_player_rank;
        initial_player_ability_ = snap.initial_player_ability;

        LevelData data;
        data.height = snap.field_height;
        data.width = snap.field_width;
        data.walls = snap.walls;
        data.next_id = snap.next_id;

        for (const auto& cs : snap.cell_statuses) {
            data.cell_statuses.push_back({cs.h, cs.w, create_status_from_snapshot(cs.type, cs.value)});
        }

        for (const auto& u : snap.units) {
            UnitTeam team = static_cast<UnitTeam>(u.team);
            if (u.is_factory) {
                Factory* fac = new Factory(u.id, team, u.turns_to_action);
                fac->set_hp_raw(u.hp, u.max_hp);
                fac->set_turns_state(u.turns_to_action, u.current_turns);
                data.starting_units.push_back({fac, u.h, u.w});
            } else {
                Robot* bot = new Robot(u.id, team, u.rank);
                bot->restore_combat_state(u.hp, u.max_hp, u.dmg, u.temp_dmg,
                                          u.sta, u.max_sta, u.rank, u.xp, u.max_xp);
                bot->set_abilities(u.abilities);
                bot->set_inventory(u.inventory);
                for (const auto& st : u.statuses) {
                    bot->add_status(create_status_from_snapshot(st.type, st.value));
                }
                data.starting_units.push_back({bot, u.h, u.w});
            }
        }

        controller_manager_ = new ControllerManager();
        engine_ = new GameEngine(data, event_queue_);
        fog_of_war_ = new FogOfWar(data.height, data.width);
        fog_of_war_->explored = snap.fog_explored;
        game_vision_ = new GameVision(*engine_, *fog_of_war_);
        view_builder_ = new ViewBuilder(*engine_, *fog_of_war_);

        event_queue_.subscribe(controller_manager_);
        if (logger_) {
            event_queue_.subscribe(logger_);
        }

        for (const auto& [id, unit_ptr] : engine_->get_units()) {
            if (id == 0) {
                controller_manager_->assign_behavior(id, BehaviorType::kPlayer);
            } else if (dynamic_cast<const Factory*>(unit_ptr)) {
                controller_manager_->assign_behavior(id, BehaviorType::kFactory);
            } else {
                controller_manager_->assign_behavior(id, BehaviorType::kRobot);
            }
        }

        event_queue_.dispatch();
        controller_manager_->start_new_round();
    }

    const std::vector<CellRenderData>& build_render_frame(HighlightMode mode) {
        if (engine_->is_unit_alive(0)) {
            const Robot* player = static_cast<const Robot*>(engine_->get_units().at(0));
            game_vision_->update_player_vision(0, player->get_vision_radius());
        }
        return view_builder_->build_frame(mode);
    }

    const PlayerHudData& build_hud_data() {
        return view_builder_->build_hud(0);
    }

    int get_field_height() const {
        return engine_->get_field().get_height();
    }

    int get_field_width() const {
        return engine_->get_field().get_width();
    }
};