#include "view_builder.hpp"

ViewBuilder::ViewBuilder(const GameEngine& engine, const FogOfWar& fog)
    : field_(engine.get_field())
    , units_(engine.get_units())
    , fog_of_war_(fog)
    , height_(field_.get_height())
    , width_(field_.get_width())
    , frame_buffer_(height_ * width_)
{}

const std::vector<CellRenderData>& ViewBuilder::build_frame(HighlightMode mode) {
    for (int h = 0; h < height_; h++) {
        for (int w = 0; w < width_; w++) {
            int index = w + h * width_;
            CellRenderData& cell = frame_buffer_[index];

            cell.entity = RenderEntityType::kEmpty;
            cell.is_highlighted = false;
            cell.has_status = field_.has_cell_status(h, w);

            cell.is_explored = fog_of_war_.explored[index];
            cell.is_visible = fog_of_war_.visible[index];

            if (!cell.is_explored) continue;

            if (mode == HighlightMode::kCellStatuses && cell.has_status && cell.is_visible) {
                cell.is_highlighted = true;
            }

            if (!field_.is_passable(h, w)) {
                cell.entity = RenderEntityType::kObstacle;
                if (mode == HighlightMode::kObstacles) {
                    cell.is_highlighted = true;
                }
                continue;
            }

            if (field_.is_occupied(h, w)) {
                int unit_id = field_.get_id_unit(h, w);
                auto it = units_.find(unit_id);
                if (it == units_.end()) continue;
                const Unit* unit = it->second;

                if (dynamic_cast<const Factory*>(unit)) {
                    cell.entity = RenderEntityType::kFactory;
                    if (mode == HighlightMode::kEnemies && unit->get_team() == UnitTeam::kEnemyTeam) {
                        cell.is_highlighted = true;
                    }
                    continue;
                }

                if (cell.is_visible) {
                    if (mode == HighlightMode::kEnemies && unit->get_team() == UnitTeam::kEnemyTeam) {
                        cell.is_highlighted = true;
                    }

                    if (unit_id == 0) {
                        cell.entity = RenderEntityType::kPlayer;
                    } else if (dynamic_cast<const Robot*>(unit)) {
                        if (unit->get_team() == UnitTeam::kEnemyTeam)
                            cell.entity = RenderEntityType::kEnemy;
                        else
                            cell.entity = RenderEntityType::kFriend;
                    }
                }
            }
        }
    }
    return frame_buffer_;
}

const PlayerHudData& ViewBuilder::build_hud(int player_id) {
    auto it = units_.find(player_id);
    if (it == units_.end()) {
        hud_data_.is_alive = false;
        return hud_data_;
    }

    const Robot* player = static_cast<const Robot*>(it->second);
    auto [h, w] = field_.get_coords(player_id);

    hud_data_.is_alive = true;
    hud_data_.h = h;
    hud_data_.w = w;
    hud_data_.hp = player->get_hp();
    hud_data_.max_hp = player->get_max_hp();
    hud_data_.dmg = player->get_dmg();
    hud_data_.sta = player->get_sta();
    hud_data_.max_sta = player->get_max_sta();
    hud_data_.rank = player->get_rank();
    hud_data_.xp = player->get_xp();
    hud_data_.max_xp = player->get_max_xp();
    hud_data_.shield = player->get_shield_value();

    hud_data_.abilities.clear();
    for (const auto& ab : player->get_abilities()) {
        std::string name;
        if (ab.type == AbilityType::kSplashAttack) name = "Удар вокруг";
        else if (ab.type == AbilityType::kRangedAttack) name = "Дальний удар";
        else if (ab.type == AbilityType::kHeal) name = "Лечение";
        else if (ab.type == AbilityType::kTeleport) name = "Телепортация";
        hud_data_.abilities.push_back(name + " (Ур." + std::to_string(ab.level) +
                                      ", STA:" + std::to_string(ab.energy_cost) + ")");
    }

    hud_data_.statuses.clear();
    for (auto* st : player->get_statuses()) {
        if (st->is_expired()) continue;
        if (st->get_type() == StatusType::kSlow)
            hud_data_.statuses.push_back("Замедление(" + std::to_string(st->get_value()) + ")");
        else if (st->get_type() == StatusType::kOverload)
            hud_data_.statuses.push_back("Перегрузка");
        else if (st->get_type() == StatusType::kBurn)
            hud_data_.statuses.push_back("Горение(" + std::to_string(st->get_value()) + ")");
        else if (st->get_type() == StatusType::kShield)
            hud_data_.statuses.push_back("Щит(" + std::to_string(st->get_value()) + ")");
    }

    hud_data_.items.clear();
    for (const auto& item : player->get_inventory()) {
        std::string name;

        if (item.type == ItemType::kHealthPotion) name = "Аптечка (+40 HP)";
        else if (item.type == ItemType::kEnergyDrink) name = "Батарея (+50 STA)";
        else if (item.type == ItemType::kAttackBooster) name = "Бустер атаки (+15 DMG на ход)";
        else name = "Неизвестный предмет";
        hud_data_.items.push_back(name);
    }

    return hud_data_;
}