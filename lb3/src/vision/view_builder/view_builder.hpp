#pragma once

#include "../../game_engine/game_engine.hpp"
#include "../fog_of_war/fog_of_war.hpp"
#include "../../render_data.hpp"

class ViewBuilder {
private:
    const Field& field_;
    const std::unordered_map<int, Unit*>& units_;
    const FogOfWar& fog_of_war_;

    int height_, width_;
    std::vector<CellRenderData> frame_buffer_;
    PlayerHudData hud_data_;

public:
    ViewBuilder(const GameEngine& engine, const FogOfWar& fog);

    const std::vector<CellRenderData>& build_frame(HighlightMode mode = HighlightMode::kNormal);
    const PlayerHudData& build_hud(int player_id = 0);
};