#include "robot_controller.hpp"

namespace rcs = robot_controller_specifications;

std::pair<int, int> RobotController::get_closest_coords_for_tp(
    const LocalView& view,
    int start_h, int start_w,
    int target_h, int target_w,
    int radius
) const {
    int init_dh = start_h - target_h;
    int init_dw = start_w - target_w;
    int init_dist_sq = init_dh * init_dh + init_dw * init_dw;
    int max_r_sq = radius * radius;

    std::queue<std::pair<int, int>> q;
    std::set<std::pair<int, int>> visited;

    q.push({target_h, target_w});
    visited.insert({target_h, target_w});

    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    while (!q.empty()) {
        auto [curr_h, curr_w] = q.front();
        q.pop();

        int dist_to_target_sq = (curr_h - target_h) * (curr_h - target_h) + 
                                (curr_w - target_w) * (curr_w - target_w);

        if (dist_to_target_sq >= init_dist_sq) {
            return {start_h, start_w};
        }

        int dist_from_start_sq = (curr_h - start_h) * (curr_h - start_h) + 
                                 (curr_w - start_w) * (curr_w - start_w);

        if (dist_from_start_sq <= max_r_sq &&
            view.valid_coords(curr_h, curr_w) &&
            view.is_passable(curr_h, curr_w) &&
            !view.is_occupied(curr_h, curr_w)) 
        {
            return {curr_h, curr_w};
        }

        for (int i = 0; i < 4; ++i) {
            int nh = curr_h + dr[i];
            int nw = curr_w + dc[i];

            if (visited.find({nh, nw}) == visited.end()) {
                int next_dist_sq = (nh - target_h) * (nh - target_h) + (nw - target_w) * (nw - target_w);
                if (next_dist_sq < init_dist_sq) {
                    visited.insert({nh, nw});
                    q.push({nh, nw});
                }
            }
        }
    }

    return {start_h, start_w};
}

std::pair<int, int> RobotController::get_next_step_bfs(
    const LocalView& view,
    int start_h, int start_w,
    int target_h, int target_w
) const {
    std::queue<std::pair<int, int>> q;
    std::map<std::pair<int, int>, std::pair<int, int>> parent;

    q.push({start_h, start_w});
    parent[{start_h, start_w}] = {-1, -1};

    int dr[] = {-1, 1, 0, 0};
    int dc[] = {0, 0, -1, 1};

    bool found = false;
    std::pair<int, int> best_node = {start_h, start_w};
    int min_dist_to_target = (start_h - target_h) * (start_h - target_h) + 
                             (start_w - target_w) * (start_w - target_w);

    while (!q.empty()) {
        auto [r, c] = q.front();
        q.pop();

        if (r == target_h && c == target_w) {
            found = true;
            best_node = {r, c};
            break;
        }

        int d_sq = (r - target_h) * (r - target_h) + (c - target_w) * (c - target_w);
        if (d_sq < min_dist_to_target && (r != start_h || c != start_w)) {
            min_dist_to_target = d_sq;
            best_node = {r, c};
        }

        for (int i = 0; i < 4; ++i) {
            int nr = r + dr[i];
            int nc = c + dc[i];
            if (view.valid_coords(nr, nc)) {
                bool is_target = (nr == target_h && nc == target_w);
                if (parent.find({nr, nc}) == parent.end() && 
                    view.is_passable(nr, nc) && 
                    (!view.is_occupied(nr, nc) || is_target)) 
                {
                    parent[{nr, nc}] = {r, c};
                    q.push({nr, nc});
                }
            }
        }
    }

    if (!found && best_node == std::make_pair(start_h, start_w)) {
        return {start_h, start_w};
    }

    std::pair<int, int> curr = best_node;
    while (parent[curr] != std::make_pair(start_h, start_w)) {
        curr = parent[curr];
    }
    return curr;
}

ActionCommand RobotController::try_tp(const LocalView& view, int target_h, int target_w) const {
    auto [my_h, my_w] = view.get_my_coords();

    std::vector<ViewAbilityInfo> abilities = view.get_my_abilities();
    for (const auto& it : abilities) {
        if (it.type == AbilityType::kTeleport && view.get_my_sta() >= it.energy_cost) {
            auto [t_h, t_w] = get_closest_coords_for_tp(view, my_h, my_w, target_h, target_w, it.radius);

            int dh = my_h - t_h;
            int dw = my_w - t_w;

            if (dh * dh + dw * dw <= 1) {
                return {ActionCommandType::kNone, view.get_my_id()};
            }

            return {
                ActionCommandType::kUseAbility, view.get_my_id(),
                t_h, t_w, static_cast<int>(AbilityType::kTeleport)
            };
        }
    }
    return {ActionCommandType::kNone, view.get_my_id()};
}

ActionCommand RobotController::go_to_coords(const LocalView& view, int target_h, int target_w) const {
    ActionCommand tp_cmd = try_tp(view, target_h, target_w);
    if (tp_cmd.type_ == ActionCommandType::kUseAbility) {
        return tp_cmd;
    }

    if (!view.can_i_move() || view.get_my_sta() < rcs::kMoveStaCost) {
        return {ActionCommandType::kEndTurn, view.get_my_id()};
    }

    auto [my_h, my_w] = view.get_my_coords();
    auto [step_h, step_w] = get_next_step_bfs(view, my_h, my_w, target_h, target_w);

    if (step_h != my_h || step_w != my_w) {
        return {ActionCommandType::kBump, view.get_my_id(), step_h, step_w};
    }

    return {ActionCommandType::kEndTurn, view.get_my_id()};
}

ActionCommand RobotController::try_heal(const LocalView& view) const {
    auto [my_h, my_w] = view.get_my_coords();
    for (const auto& ab : view.get_my_abilities()) {
        if (ab.type == AbilityType::kHeal && view.get_my_sta() >= ab.energy_cost) {
            return {
                ActionCommandType::kUseAbility, view.get_my_id(),
                my_h, my_w, static_cast<int>(AbilityType::kHeal)
            };
        }
    }
    return {ActionCommandType::kNone, view.get_my_id()};
}

ActionCommand RobotController::try_attack_abilities(const LocalView& view, int target_h, int target_w) const {
    auto [my_h, my_w] = view.get_my_coords();
    int dh = my_h - target_h;
    int dw = my_w - target_w;
    int dist_sq = dh * dh + dw * dw;

    for (const auto& ab : view.get_my_abilities()) {
        if (view.get_my_sta() < ab.energy_cost) continue;

        if (ab.type == AbilityType::kSplashAttack && dist_sq <= ab.radius * ab.radius) {
            return {
                ActionCommandType::kUseAbility, view.get_my_id(),
                my_h, my_w, static_cast<int>(AbilityType::kSplashAttack)
            };
        }

        if (ab.type == AbilityType::kRangedAttack && dist_sq <= ab.radius * ab.radius && dist_sq > 1) {
            return {
                ActionCommandType::kUseAbility, view.get_my_id(),
                target_h, target_w, static_cast<int>(AbilityType::kRangedAttack)
            };
        }
    }
    return {ActionCommandType::kNone, view.get_my_id()};
}

ActionCommand RobotController::safe_behavior(const LocalView& view) const {
    std::vector<std::pair<int, int>> friends = view.get_visible_friends();
    auto [my_h, my_w] = view.get_my_coords();

    if (!friends.empty()) {
        int min_h = friends[0].first;
        int min_w = friends[0].second;
        int dh = my_h - min_h;
        int dw = my_w - min_w;
        int min_dist = dh * dh + dw * dw;

        for (auto& it : friends) {
            dh = my_h - it.first;
            dw = my_w - it.second;
            int dist = dh * dh + dw * dw;

            if (dist < min_dist) {
                min_h = it.first;
                min_w = it.second;
                min_dist = dist;
            }
        }

        if (min_dist == 1) {
            if (view.get_my_sta() >= rcs::kInteractStaCost)
                return {ActionCommandType::kBump, view.get_my_id(), min_h, min_w};
            else
                return {ActionCommandType::kEndTurn, view.get_my_id()};
        }

        return go_to_coords(view, min_h, min_w);
    }

    std::vector<std::pair<int, int>> enemies = view.get_visible_enemies();

    if (!enemies.empty()) {
        int len = static_cast<int>(enemies.size());
        int h_c = 0;
        int w_c = 0;

        for (auto& it : enemies) {
            h_c += it.first;
            w_c += it.second;
        }

        h_c /= len;
        w_c /= len;

        int dh = my_h - h_c;
        int dw = my_w - w_c;

        if (dh == 0 && dw == 0) dh = 1;

        return go_to_coords(view, my_h + dh, my_w + dw);
    }

    return {ActionCommandType::kEndTurn, view.get_my_id()};
}

ActionCommand RobotController::aggressive_behavior(const LocalView& view) const {
    std::vector<std::pair<int, int>> enemies = view.get_visible_enemies();
    auto [my_h, my_w] = view.get_my_coords();

    if (!enemies.empty()) {
        int min_h = enemies[0].first;
        int min_w = enemies[0].second;
        int dh = my_h - min_h;
        int dw = my_w - min_w;
        int min_dist = dh * dh + dw * dw;

        for (auto& it : enemies) {
            dh = my_h - it.first;
            dw = my_w - it.second;
            int dist = dh * dh + dw * dw;

            if (dist < min_dist) {
                min_h = it.first;
                min_w = it.second;
                min_dist = dist;
            }
        }

        ActionCommand ab_cmd = try_attack_abilities(view, min_h, min_w);
        if (ab_cmd.type_ == ActionCommandType::kUseAbility) {
            return ab_cmd;
        }

        if (min_dist == 1) {
            if (view.get_my_sta() >= rcs::kInteractStaCost)
                return {ActionCommandType::kBump, view.get_my_id(), min_h, min_w};
            else
                return {ActionCommandType::kEndTurn, view.get_my_id()};
        }

        return go_to_coords(view, min_h, min_w);
    }

    return {ActionCommandType::kEndTurn, view.get_my_id()};
}

ActionCommand RobotController::make_decision(const LocalView& view) const {
    int my_sta = view.get_my_sta();

    if (my_sta < rcs::kMoveStaCost) {
        return {ActionCommandType::kEndTurn, view.get_my_id()};
    }

    int my_hp = view.get_my_hp();
    int my_max_hp = view.get_my_max_hp();

    if (my_hp <= my_max_hp - rcs::kTresholdHp) {
        ActionCommand cmd = try_heal(view);
        if (cmd.type_ == ActionCommandType::kUseAbility) return cmd;
    }

    if (my_hp <= my_max_hp * rcs::kCriticalHpRatio) {
        return safe_behavior(view);
    }

    ActionCommand cmd = aggressive_behavior(view);

    if (cmd.type_ == ActionCommandType::kEndTurn) return safe_behavior(view);
    return cmd;
}