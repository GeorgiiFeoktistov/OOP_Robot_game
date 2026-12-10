#include "application.hpp"

Application::Application(const std::string& controls_cfg)
    : input_manager_(controls_cfg)
    , visualizer_(new Visualizer<StandardRenderStyle>())
    , logger_(new Logger<SingleFileSink>())
{
    if (input_manager_.is_using_defaults()) {
        logger_->log(LogLevel::kProgramError, "Некорректный или отсутствующий конфиг управления: " + controls_cfg);
        visualizer_->draw_controls_warning(controls_cfg);
    }
}

Application::~Application() {
    delete logger_;
    delete visualizer_;
}

int Application::read_int_with_prompt(const std::string& prompt) const {
    visualizer_->draw_prompt(prompt);
    while (true) {
        auto val = input_manager_.read_int();
        if (val.has_value()) return *val;
        visualizer_->draw_prompt("Ошибка ввода. Повторите: ");
    }
}

std::pair<int, int> Application::read_coords_with_prompt(const std::string& prompt) const {
    visualizer_->draw_prompt(prompt);
    while (true) {
        auto coords = input_manager_.read_coords();
        if (coords.has_value()) return *coords;
        visualizer_->draw_prompt("Введите два числа (h w): ");
    }
}

std::string Application::read_string_with_prompt(const std::string& prompt) const {
    visualizer_->draw_prompt(prompt);
    while (true) {
        auto val = input_manager_.read_string();
        if (val.has_value()) return *val;
        visualizer_->draw_prompt("Ошибка ввода. Повторите: ");
    }
}

int Application::choose_initial_ability() const {
    visualizer_->draw_initial_ability_menu();
    while (true) {
        int choice = read_int_with_prompt("Ваш выбор (0..3): ");
        if (choice >= 0 && choice <= 3) return choice;
    }
}

std::optional<GameSnapshot> Application::select_and_load_save() const {
    std::vector<std::string> saves = save_manager_.list_saves();
    if (saves.empty()) {
        visualizer_->draw_message("Сохранений пока нет.");
        return std::nullopt;
    }

    visualizer_->draw_saves_list(saves);
    while (true) {
        int choice = read_int_with_prompt("Выберите сохранение (0 - отмена): ");
        if (choice == 0) return std::nullopt;
        if (choice >= 1 && choice <= static_cast<int>(saves.size())) {
            const std::string& save_name = saves[choice - 1];
            logger_->log(LogLevel::kProgramInfo, "Попытка загрузки сохранения: " + save_name);

            std::string err;
            auto loaded = save_manager_.load(save_name, err);
            if (!loaded.has_value()) {
                logger_->log(LogLevel::kProgramError, "Ошибка загрузки '" + save_name + "': " + err);
                visualizer_->draw_message("[ОШИБКА ЗАГРУЗКИ] " + err);
                return std::nullopt;
            }
            logger_->log(LogLevel::kProgramInfo, "Сохранение успешно загружено: " + save_name);
            return loaded;
        }
    }
}

void Application::configure_visualizer() {
    visualizer_->draw_visual_settings_menu();
    int choice = read_int_with_prompt("Выберите вариант: ");

    if (choice == 1) {
        delete visualizer_;
        visualizer_ = new Visualizer<StandardRenderStyle>();
        logger_->log(LogLevel::kProgramInfo, "Выбрана стандартная визуализация");
        visualizer_->draw_message("Установлена стандартная визуализация.");
    } else if (choice == 2) {
        std::string path = read_string_with_prompt("Введите путь к файлу настроек (например, visual.cfg): ");
        FileRenderStyle style(path);
        if (!style.is_loaded()) {
            logger_->log(LogLevel::kProgramError, "Ошибка загрузки визуализации из файла: " + path);
            visualizer_->draw_message("[ОШИБКА] Не удалось загрузить файл '" + path + "'. Текущая визуализация сохранена.");
            return;
        }
        delete visualizer_;
        visualizer_ = new Visualizer<FileRenderStyle>(std::move(style));
        logger_->log(LogLevel::kProgramInfo, "Загружена визуализация из файла: " + path);
        visualizer_->draw_message("Визуализация успешно загружена из '" + path + "'.");
    }
}

void Application::configure_controls() {
    while (true) {
        auto bindings = input_manager_.get_current_bindings();
        int reset_option = static_cast<int>(bindings.size()) + 1;

        visualizer_->draw_controls_bindings(bindings);
        int choice = read_int_with_prompt("Выберите действие для переназначения: ");

        if (choice == 0) {
            break;
        }

        if (choice == reset_option) {
            input_manager_.reset_to_defaults();
            input_manager_.save_to_file();
            logger_->log(LogLevel::kProgramInfo, "Управление сброшено по умолчанию");
            visualizer_->draw_message("Управление сброшено по умолчанию и сохранено.");
            continue;
        }

        if (choice >= 1 && choice <= static_cast<int>(bindings.size())) {
            std::string key_str = read_string_with_prompt("Введите новую клавишу (1 символ): ");
            if (key_str.size() != 1) {
                visualizer_->draw_message("[ОШИБКА] Нужно ввести ровно один символ.");
                continue;
            }

            if (!input_manager_.rebind_command(choice - 1, key_str[0])) {
                visualizer_->draw_message("[ОШИБКА] Клавиша '" + key_str + "' уже занята другой командой.");
                continue;
            }

            input_manager_.save_to_file();
            logger_->log(LogLevel::kProgramInfo, "Переназначена клавиша для " + bindings[choice - 1].first);
            visualizer_->draw_message("Клавиша обновлена и сохранена в файл.");
        }
    }
}

void Application::configure_logger() {
    while (true) {
        visualizer_->draw_logger_settings_menu(logger_->get_mask(), split_log_files_);
        int choice = read_int_with_prompt("Выберите пункт: ");

        if (choice == 0) break;
        if (choice == 1) logger_->toggle_level(LogLevel::kProgramInfo);
        else if (choice == 2) logger_->toggle_level(LogLevel::kGameInfo);
        else if (choice == 3) logger_->toggle_level(LogLevel::kProgramError);
        else if (choice == 4) logger_->toggle_level(LogLevel::kGameError);
        else if (choice == 5) {
            unsigned int mask = logger_->get_mask();
            split_log_files_ = !split_log_files_;
            delete logger_;
            if (split_log_files_) {
                logger_ = new Logger<SplitFileSink>(mask);
            } else {
                logger_ = new Logger<SingleFileSink>(mask);
            }
        } else if (choice == 6) {
            logger_->set_mask(static_cast<unsigned int>(LogLevel::kAll));
        } else if (choice == 7) {
            logger_->set_mask(static_cast<unsigned int>(LogLevel::kNone));
        } else if (choice == 8) {
            namespace fs = std::filesystem;
            if (fs::exists("logs") && fs::is_directory("logs")) {
                for (const auto& entry : fs::directory_iterator("logs")) {
                    if (entry.is_regular_file() && entry.path().extension() == ".log") {
                        std::error_code ec;
                        fs::resize_file(entry.path(), 0, ec);
                    }
                }
            }
            visualizer_->draw_message("Все файлы логов очищены.");
        }
    }
}

void Application::start_new_game() {
    visualizer_->draw_mode_menu();
    int mode = read_int_with_prompt("Ваш выбор (1..3): ");
    int ability = choose_initial_ability();

    logger_->log(LogLevel::kProgramInfo, "Старт новой игры (режим " + std::to_string(mode) + ")");

    GameResult res = GameResult::kExitToMenu;
    try {
        if (mode == 1) {
            Game<FixedLevelStrategy> game(ability, logger_);
            res = run_game_loop(game, 1);
        } else if (mode == 2) {
            Game<RandomLevelStrategy<3>> game(ability, logger_);
            res = run_game_loop(game, 2);
        } else {
            Game<InfiniteLevelStrategy> game(ability, logger_);
            res = run_game_loop(game, 3);
        }
        if (!pending_load_.has_value()) {
            visualizer_->draw_game_result(static_cast<int>(res));
        }
    } catch (const std::exception& ex) {
        logger_->log(LogLevel::kProgramError, ex.what());
        visualizer_->draw_message(std::string("\n[ОШИБКА] ") + ex.what());
    }
}

void Application::start_from_snapshot(const GameSnapshot& snap) {
    GameResult res = GameResult::kExitToMenu;
    try {
        if (snap.game_mode == 1) {
            Game<FixedLevelStrategy> game(snap.initial_player_ability, logger_);
            game.restore_from_snapshot(snap);
            res = run_game_loop(game, 1, true);
        } else if (snap.game_mode == 2) {
            Game<RandomLevelStrategy<3>> game(snap.initial_player_ability, logger_);
            game.restore_from_snapshot(snap);
            res = run_game_loop(game, 2, true);
        } else {
            Game<InfiniteLevelStrategy> game(snap.initial_player_ability, logger_);
            game.restore_from_snapshot(snap);
            res = run_game_loop(game, 3, true);
        }
        if (!pending_load_.has_value()) {
            visualizer_->draw_game_result(static_cast<int>(res));
        }
    } catch (const std::exception& ex) {
        logger_->log(LogLevel::kProgramError, ex.what());
        visualizer_->draw_message(std::string("\n[ОШИБКА] ") + ex.what());
    }
}

void Application::run() {
    logger_->log(LogLevel::kProgramInfo, "Запуск программы");
    while (true) {
        visualizer_->draw_main_menu();
        int choice = read_int_with_prompt("Выберите пункт: ");
        if (choice == 1) {
            start_new_game();
        } else if (choice == 2) {
            auto loaded = select_and_load_save();
            if (loaded.has_value()) {
                pending_load_ = *loaded;
            }
        } else if (choice == 3) {
            configure_visualizer();
        } else if (choice == 4) {
            configure_controls();
        } else if (choice == 5) {
            configure_logger();
        } else if (choice == 0) {
            logger_->log(LogLevel::kProgramInfo, "Завершение работы программы");
            break;
        }

        while (pending_load_.has_value()) {
            GameSnapshot snap = *pending_load_;
            pending_load_.reset();
            start_from_snapshot(snap);
        }
    }
}