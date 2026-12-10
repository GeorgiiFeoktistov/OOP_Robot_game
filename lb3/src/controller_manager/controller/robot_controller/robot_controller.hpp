#pragma once

#include "../controller.hpp"
#include <queue>
#include <map>
#include <set>
#include <cmath>
#include <vector>

namespace robot_controller_specifications {
    inline constexpr int kMoveStaCost = 20;
    inline constexpr int kInteractStaCost = 40;
    inline constexpr int kTresholdHp = 25;
    inline constexpr float kCriticalHpRatio = 0.35f;
}

class RobotController : public IController {
private:
    std::pair<int, int> get_closest_coords_for_tp(
        const LocalView& view,
        int start_h, int start_w,
        int target_h, int target_w,
        int radius
    ) const;

    std::pair<int, int> get_next_step_bfs(
        const LocalView& view,
        int start_h, int start_w,
        int target_h, int target_w
    ) const;

    ActionCommand try_tp(const LocalView& view, int target_h, int target_w) const;
    ActionCommand go_to_coords(const LocalView& view, int target_h, int target_w) const;
    ActionCommand try_heal(const LocalView& view) const;
    ActionCommand try_attack_abilities(const LocalView& view, int target_h, int target_w) const;

    ActionCommand safe_behavior(const LocalView& view) const;
    ActionCommand aggressive_behavior(const LocalView& view) const;

public:
    ~RobotController() override = default;

    ActionCommand make_decision(const LocalView& view) const override;
};