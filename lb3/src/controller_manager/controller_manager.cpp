#include "controller_manager.hpp"

ControllerManager::ControllerManager() {
    brains_[BehaviorType::kRobot]   = new RobotController();
    brains_[BehaviorType::kFactory] = new FactoryController();
}

ControllerManager::~ControllerManager() {
    for (auto& pair : brains_) {
        delete pair.second;
    }
}

bool ControllerManager::advance_to_valid_actor() {
    while (current_acting_unit_ == -1 ||
           unit_behaviors_.find(current_acting_unit_) == unit_behaviors_.end()) {
        if (turn_order_.empty()) {
            current_acting_unit_ = -1;
            return false;
        }
        current_acting_unit_ = turn_order_.front();
        turn_order_.pop();
    }
    return true;
}

void ControllerManager::assign_behavior(int unit_id, BehaviorType type) {
    unit_behaviors_[unit_id] = type;
}

void ControllerManager::on_event(const Event& event) {
    if (event.type == EventType::kUnitDied) {
        unit_behaviors_.erase(event.target_id);
        if (current_acting_unit_ == event.target_id) {
            current_acting_unit_ = -1;
        }
    } else if (event.type == EventType::kUnitSpawned) {
        if (unit_behaviors_.find(event.actor_id) == unit_behaviors_.end()) {
            unit_behaviors_[event.actor_id] = BehaviorType::kRobot;
        }
    }
}

void ControllerManager::start_new_round() {
    while (!turn_order_.empty()) turn_order_.pop();

    if (unit_behaviors_.count(0)) {
        turn_order_.push(0);
    }
    for (const auto& [id, behavior] : unit_behaviors_) {
        if (id != 0) {
            turn_order_.push(id);
        }
    }
    current_acting_unit_ = -1;
}

bool ControllerManager::is_player_turn() {
    if (!advance_to_valid_actor()) return false;
    return unit_behaviors_.at(current_acting_unit_) == BehaviorType::kPlayer;
}

bool ControllerManager::execute_player_command(ActionCommand& cmd, ICommandExecutor& executor) {
    if (!is_player_turn()) return false;

    if (cmd.type_ == ActionCommandType::kEndTurn) {
        current_acting_unit_ = -1;
        return true;
    }

    if (cmd.type_ == ActionCommandType::kNone) {
        return true;
    }

    return executor.execute(cmd);
}

bool ControllerManager::do_ai_step(const IVisionProvider& vision, ICommandExecutor& executor) {
    if (!advance_to_valid_actor()) return false;

    BehaviorType behavior = unit_behaviors_.at(current_acting_unit_);
    if (behavior == BehaviorType::kPlayer) return false;

    LocalView view = vision.create_local_view(current_acting_unit_);
    ActionCommand cmd = brains_.at(behavior)->make_decision(view);

    if (cmd.type_ == ActionCommandType::kEndTurn) {
        current_acting_unit_ = -1;
        return true;
    }

    if (cmd.type_ == ActionCommandType::kNone) {
        return true;
    }

    bool ok = executor.execute(cmd);
    if (behavior == BehaviorType::kFactory || !ok) {
        current_acting_unit_ = -1;
    }

    return true;
}

bool ControllerManager::has_pending_actors() {
    return advance_to_valid_actor();
}

int ControllerManager::get_current_acting_unit() const {
    return current_acting_unit_;
}