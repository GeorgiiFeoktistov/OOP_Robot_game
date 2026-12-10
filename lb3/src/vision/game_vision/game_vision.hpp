#pragma once

#include "../../game_engine/game_engine.hpp"
#include "../fog_of_war/fog_of_war.hpp"
#include "../i_vision_provider.hpp"
#include "../local_view/local_view.hpp"

class GameVision : public IVisionProvider {
private:
    const Field& field_;
    const std::unordered_map<int, Unit*>& units_;
    FogOfWar& fog_of_war_;
    std::vector<AbilityStats> empty_abilities_;

    const Unit& get_unit(int id) const;
    std::vector<std::pair<int, int>> get_visible_by_alliance(int id, int radius, bool enemies) const;

public:
    GameVision(const GameEngine& engine, FogOfWar& fog);

    void update_player_vision(int player_id, int radius);

    std::pair<int, int> get_coords(int id) const override;
    bool is_passable(int h, int w) const override;
    bool is_occupied(int h, int w) const override;

    int get_unit_hp(int id) const override;
    int get_unit_max_hp(int id) const override;
    int get_unit_sta(int id) const override;
    bool can_unit_move(int id) const override;
    std::vector<ViewAbilityInfo> get_unit_abilities(int id) const override;

    std::vector<std::pair<int, int>> get_visible_enemies(int id, int radius) const override;
    std::vector<std::pair<int, int>> get_visible_friends(int id, int radius) const override;

    LocalView create_local_view(int unit_id) const override;
};