#include "standard_render_style.hpp"

CellStyle StandardRenderStyle::resolve(const CellRenderData& cell, HighlightMode) const {
    if (!cell.is_explored) {
        return {'#', ""};
    }

    char sym = '?';
    switch (cell.entity) {
        case RenderEntityType::kPlayer:   sym = 'm'; break;
        case RenderEntityType::kEnemy:    sym = 'e'; break;
        case RenderEntityType::kFriend:   sym = 'f'; break;
        case RenderEntityType::kFactory:  sym = 'B'; break;
        case RenderEntityType::kObstacle: sym = 'X'; break;
        case RenderEntityType::kEmpty:    sym = (cell.has_status && cell.is_visible) ? '*' : '.'; break;
        default:                          sym = '?'; break;
    }

    if (cell.is_highlighted) {
        return {sym, "\x1B[1;33;41m"};
    }
    if (cell.entity == RenderEntityType::kPlayer) {
        return {sym, "\x1B[1;32m"};
    }
    if (cell.entity == RenderEntityType::kEnemy || cell.entity == RenderEntityType::kFactory) {
        return {sym, "\x1B[1;31m"};
    }
    if (cell.entity == RenderEntityType::kFriend) {
        return {sym, "\x1B[1;36m"};
    }

    return {sym, ""};
}