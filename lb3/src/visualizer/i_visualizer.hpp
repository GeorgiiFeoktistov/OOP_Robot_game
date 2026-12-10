#pragma once

#include "../render_data.hpp"
#include <vector>
#include <string>
#include <utility>

class IVisualizer {
public:
    virtual ~IVisualizer() = default;

    virtual void draw(const std::vector<CellRenderData>& frame,
                      const PlayerHudData& hud,
                      int field_h, int field_w,
                      HighlightMode mode) const = 0;

    virtual void draw_level_up_menu(int new_rank) const = 0;
    virtual void draw_main_menu() const = 0;
    virtual void draw_mode_menu() const = 0;
    virtual void draw_initial_ability_menu() const = 0;
    virtual void draw_visual_settings_menu() const = 0;
    virtual void draw_controls_bindings(const std::vector<std::pair<std::string, char>>& bindings) const = 0;
    virtual void draw_logger_settings_menu(unsigned int mask, bool is_split_mode) const = 0;
    virtual void draw_saves_list(const std::vector<std::string>& saves) const = 0;
    virtual void draw_game_result(int result_code) const = 0;
    virtual void draw_message(const std::string& message) const = 0;
    virtual void draw_prompt(const std::string& prompt) const = 0;
    virtual void draw_controls_warning(const std::string& config_path) const = 0;
};