#pragma once

#include "controller/controller.hpp"
#include "controller/robot_controller/robot_controller.hpp"
#include "controller/factory_controller/factory_controller.hpp"
#include "../vision/local_view/local_view.hpp"
#include "../i_ivent_listener.hpp"
#include "../event_queue/event_queue.hpp"
#include "../i_command_executor.hpp"
#include "../vision/i_vision_provider.hpp"

#include <unordered_map>
#include <queue>

enum class BehaviorType {
    kPlayer,
    kRobot,
    kFactory
};

class ControllerManager : public IEventListener {
private:
    std::unordered_map<BehaviorType, IController*> brains_;
    std::unordered_map<int, BehaviorType> unit_behaviors_;

    std::queue<int> turn_order_;
    int current_acting_unit_ = -1;

    bool advance_to_valid_actor();

public:
    ControllerManager();
    ~ControllerManager() override;

    void assign_behavior(int unit_id, BehaviorType type);
    void on_event(const Event& event) override;

    void start_new_round();
    bool is_player_turn();
    bool execute_player_command(ActionCommand& cmd, ICommandExecutor& executor);
    bool do_ai_step(const IVisionProvider& vision, ICommandExecutor& executor);
    bool has_pending_actors();
    int get_current_acting_unit() const;
};