#pragma once

#include "../input_manager/input_manager.hpp"
#include "../visualizer/i_visualizer.hpp"
#include "../visualizer/visualizer.hpp"
#include "../visualizer/file_render_style.hpp"
#include "../save_manager/save_manager.hpp"
#include "../logger/i_logger.hpp"
#include "../logger/logger.hpp"
#include "../logger/split_file_sink.hpp"
#include "../game/game.hpp"
#include "../level_builder/fixed_level_strategy.hpp"
#include "../level_builder/random_level_strategy.hpp"
#include "../level_builder/infinite_level_strategy.hpp"
#include <string>
#include <optional>
#include <thread>
#include <chrono>

class Application {
private:
    InputManager input_manager_;
    IVisualizer* visualizer_ = nullptr;
    ILogger* logger_ = nullptr;
    bool split_log_files_ = false;
    SaveManager save_manager_;
    HighlightMode highlight_mode_ = HighlightMode::kNormal;
    std::optional<GameSnapshot> pending_load_;

    int read_int_with_prompt(const std::string& prompt) const;
    std::pair<int, int> read_coords_with_prompt(const std::string& prompt) const;
    std::string read_string_with_prompt(const std::string& prompt) const;

    int choose_initial_ability() const;
    std::optional<GameSnapshot> select_and_load_save() const;
    void configure_visualizer();
    void configure_controls();
    void configure_logger();
    void start_new_game();
    void start_from_snapshot(const GameSnapshot& snap);

    template <typename LevelStrategy>
    GameResult run_game_loop(Game<LevelStrategy>& game, int game_mode, bool already_initialized = false);

public:
    explicit Application(const std::string& controls_cfg = "controls.cfg");
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void run();
};

template <typename LevelStrategy>
GameResult Application::run_game_loop(Game<LevelStrategy>& game, int game_mode, bool already_initialized) {
    highlight_mode_ = HighlightMode::kNormal;
    if (!already_initialized) {
        game.start();
    }

    auto render = [&]() {
        const auto& frame = game.build_render_frame(highlight_mode_);
        const auto& hud = game.build_hud_data();
        visualizer_->draw(frame, hud, game.get_field_height(), game.get_field_width(), highlight_mode_);
    };

    render();

    while (!game.is_finished()) {
        while (game.has_pending_level_up()) {
            visualizer_->draw_level_up_menu(game.get_next_upgrade_rank());
            int choice = read_int_with_prompt("Ваш выбор (0..3): ");
            if (choice >= 0 && choice <= 3) {
                game.apply_player_command({ActionCommandType::kChooseUpgrade, 0, -1, -1, choice});
                render();
            }
        }

        if (game.is_finished()) break;

        if (game.is_player_turn()) {
            visualizer_->draw_prompt("Введите команду: ");
            UserCommand ucmd = input_manager_.get_command();
            auto [my_h, my_w] = game.get_player_coords();

            if (ucmd == UserCommand::kQuit) {
                logger_->log(LogLevel::kProgramInfo, "Выход из игры в главное меню");
                return GameResult::kExitToMenu;
            }

            if (ucmd == UserCommand::kSwitchHighlight) {
                int next_mode = (static_cast<int>(highlight_mode_) + 1) % 4;
                highlight_mode_ = static_cast<HighlightMode>(next_mode);
                render();
                continue;
            }

            if (ucmd == UserCommand::kSaveGame) {
                std::string name = read_string_with_prompt("Введите название сохранения: ");
                std::string err;
                if (save_manager_.save(name, game.create_snapshot(game_mode), err)) {
                    logger_->log(LogLevel::kProgramInfo, "Игра сохранена: " + name);
                    visualizer_->draw_message("Сохранение '" + name + "' успешно создано.");
                } else {
                    logger_->log(LogLevel::kProgramError, "Ошибка сохранения '" + name + "': " + err);
                    visualizer_->draw_message("[ОШИБКА СОХРАНЕНИЯ] " + err);
                }
                continue;
            }

            if (ucmd == UserCommand::kLoadGame) {
                auto loaded = select_and_load_save();
                if (!loaded.has_value()) {
                    continue;
                }
                if (loaded->game_mode == game_mode) {
                    game.restore_from_snapshot(*loaded);
                    render();
                    continue;
                }
                pending_load_ = *loaded;
                return GameResult::kExitToMenu;
            }

            ActionCommand cmd{ActionCommandType::kNone, 0};
            if (ucmd == UserCommand::kMoveUp) {
                cmd = {ActionCommandType::kBump, 0, my_h - 1, my_w, -1};
            } else if (ucmd == UserCommand::kMoveDown) {
                cmd = {ActionCommandType::kBump, 0, my_h + 1, my_w, -1};
            } else if (ucmd == UserCommand::kMoveLeft) {
                cmd = {ActionCommandType::kBump, 0, my_h, my_w - 1, -1};
            } else if (ucmd == UserCommand::kMoveRight) {
                cmd = {ActionCommandType::kBump, 0, my_h, my_w + 1, -1};
            } else if (ucmd == UserCommand::kUseAbility) {
                int ab = read_int_with_prompt("Тип способности (0-Вокруг, 1-Дальний, 2-Лечение, 3-Телепорт): ");
                int th = my_h;
                int tw = my_w;
                if (ab == 1 || ab == 3) {
                    auto coords = read_coords_with_prompt("Целевые координаты (h w): ");
                    th = coords.first;
                    tw = coords.second;
                }
                cmd = {ActionCommandType::kUseAbility, 0, th, tw, ab};
            } else if (ucmd == UserCommand::kUseItem) {
                int idx = read_int_with_prompt("Индекс предмета в инвентаре (начиная с 0): ");
                cmd = {ActionCommandType::kUseItem, 0, -1, -1, idx};
            } else if (ucmd == UserCommand::kEndTurn) {
                cmd = {ActionCommandType::kEndTurn, 0};
            } else {
                continue;
            }

            game.apply_player_command(cmd);
            render();
        } else {
            game.step_ai();
            render();
            std::this_thread::sleep_for(std::chrono::milliseconds(120));
        }
    }

    return game.get_result();
}