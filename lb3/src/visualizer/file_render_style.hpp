#pragma once

#include "cell_style.hpp"
#include "standard_render_style.hpp"
#include "../render_data.hpp"

#include <string>
#include <unordered_map>

class FileRenderStyle {
private:
    std::unordered_map<std::string, CellStyle> styles_;
    StandardRenderStyle fallback_;
    bool loaded_ = false;

    static std::string mode_to_key(HighlightMode mode);
    static std::string cell_to_entity_key(const CellRenderData& cell);
    static std::string parse_color(const std::string& color_name);

public:
    explicit FileRenderStyle(const std::string& config_path = "visual.cfg");

    bool load_from_file(const std::string& path);
    bool is_loaded() const;
    CellStyle resolve(const CellRenderData& cell, HighlightMode mode) const;
};