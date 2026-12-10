#pragma once

#include "cell_style.hpp"
#include "../render_data.hpp"

class StandardRenderStyle {
public:
    CellStyle resolve(const CellRenderData& cell, HighlightMode mode) const;
};