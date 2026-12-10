#pragma once

#include "i_visualizer.hpp"
#include "standard_render_style.hpp"
#include "../render_data.hpp"

#include <iostream>
#include <iomanip>
#include <vector>
#include <string>
#include <algorithm>
#include <utility>

template <typename StylePolicy = StandardRenderStyle>
class Visualizer : public IVisualizer {
private:
    const int CAM_HEIGHT = 20;
    const int CAM_WIDTH = 20;

    StylePolicy style_;

    void print_colored_cell(const CellRenderData& cell, HighlightMode mode) const {
        CellStyle st = style_.resolve(cell, mode);
        if (!st.ansi_color.empty()) {
            std::cout << st.ansi_color << st.symbol << "\x1B[0m ";
        } else {
            std::cout << st.symbol << " ";
        }
    }

    void clear_screen() const {
        std::cout << "\x1B[2J\x1B[H";
    }

public:
    explicit Visualizer(StylePolicy style = StylePolicy())
        : style_(std::move(style))
    {}

    ~Visualizer() override = default;

    void draw(const std::vector<CellRenderData>& frame,
              const PlayerHudData& hud,
              int field_h, int field_w,
              HighlightMode mode) const override
    {
        clear_screen();

        std::string mode_str = "Стандартный";
        if (mode == HighlightMode::kEnemies) mode_str = "Подсветка врагов";
        else if (mode == HighlightMode::kObstacles) mode_str = "Подсветка препятствий";
        else if (mode == HighlightMode::kCellStatuses) mode_str = "Подсветка статусов клеток";

        std::cout << "=== ROBOT COMMANDER === [Режим: " << mode_str << "]\n";
        if (hud.is_alive) {
            std::cout << "HP: " << hud.hp << "/" << hud.max_hp
                      << " (Щит: " << hud.shield << ") | STA: " << hud.sta << "/" << hud.max_sta
                      << " | DMG: " << hud.dmg << " | РАНГ: " << hud.rank
                      << " (XP: " << hud.xp << "/" << hud.max_xp << ") | POS: [" << hud.h << ", " << hud.w << "]\n";

            std::cout << "Способности: ";
            for (const auto& ab : hud.abilities) std::cout << "[" << ab << "] ";
            std::cout << "\nСтатусы: ";
            if (hud.statuses.empty()) std::cout << "нет";
            for (const auto& st : hud.statuses) std::cout << "[" << st << "] ";
            std::cout << "\nИнвентарь: ";
            if (hud.items.empty()) std::cout << "пусто";
            for (size_t i = 0; i < hud.items.size(); ++i) std::cout << i << ":" << hud.items[i] << " ";
            std::cout << "\n\n";
        } else {
            std::cout << ">>> ИГРОК УНИЧТОЖЕН <<<\n\n";
        }

        int render_h = std::min(CAM_HEIGHT, field_h);
        int render_w = std::min(CAM_WIDTH, field_w);

        int start_h = std::max(hud.h - (render_h / 2), 0);
        int start_w = std::max(hud.w - (render_w / 2), 0);

        if (start_h + render_h > field_h) start_h = field_h - render_h;
        if (start_w + render_w > field_w) start_w = field_w - render_w;

        std::cout << "    ";
        for (int w = start_w; w < start_w + render_w; ++w) {
            if (w >= 10) std::cout << (w / 10) << " ";
            else std::cout << "  ";
        }

        std::cout << "\n    ";
        for (int w = start_w; w < start_w + render_w; ++w) {
            std::cout << (w % 10) << " ";
        }
        std::cout << "\n";

        for (int h = start_h; h < start_h + render_h; ++h) {
            std::cout << std::setw(2) << h << "| ";
            for (int w = start_w; w < start_w + render_w; ++w) {
                int index = w + h * field_w;
                print_colored_cell(frame[index], mode);
            }
            std::cout << "|\n";
        }
    }

    void draw_level_up_menu(int new_rank) const override {
        std::cout << "\n========================================\n";
        std::cout << " ПОВЫШЕНИЕ РАНГА! Ваш новый ранг: " << new_rank << "\n";
        std::cout << " Выберите способность для изучения или улучшения:\n";
        std::cout << " 0 - Удар вокруг (+радиус, накладывает Перегрузку)\n";
        std::cout << " 1 - Дальний удар (+урон, накладывает Горение)\n";
        std::cout << " 2 - Лечение (+лечение, избыток уходит в Щит)\n";
        std::cout << " 3 - Телепортация (-стоимость энергии)\n";
        std::cout << "========================================\n";
    }

    void draw_main_menu() const override {
        std::cout << "\n=== ГЛАВНОЕ МЕНЮ ===\n"
                  << "1 - Новая игра\n"
                  << "2 - Загрузить игру\n"
                  << "3 - Настройка визуализации\n"
                  << "4 - Настройка управления\n"
                  << "5 - Настройка логирования\n"
                  << "0 - Выход\n";
    }

    void draw_mode_menu() const override {
        std::cout << "\nВыберите режим игры:\n"
                  << "1 - Фиксированные уровни (из файлов)\n"
                  << "2 - Случайные уровни (3 уровня)\n"
                  << "3 - Бесконечный режим\n";
    }

    void draw_initial_ability_menu() const override {
        std::cout << "\nВыберите начальную способность робота игрока:\n"
                  << "0 - Удар вокруг\n"
                  << "1 - Дальний удар\n"
                  << "2 - Лечение\n"
                  << "3 - Телепортация\n";
    }

    void draw_visual_settings_menu() const override {
        std::cout << "\n=== НАСТРОЙКА ВИЗУАЛИЗАЦИИ ===\n"
                  << "1 - Стандартная визуализация\n"
                  << "2 - Настраиваемая из файла\n"
                  << "0 - Назад\n";
    }

    void draw_controls_bindings(const std::vector<std::pair<std::string, char>>& bindings) const override {
        std::cout << "\n=== НАСТРОЙКА УПРАВЛЕНИЯ ===\n";
        for (size_t i = 0; i < bindings.size(); ++i) {
            std::cout << (i + 1) << " - " << bindings[i].first << " : [" << bindings[i].second << "]\n";
        }
        std::cout << (bindings.size() + 1) << " - Сбросить по умолчанию\n";
        std::cout << "0 - Назад\n";
    }

    void draw_logger_settings_menu(unsigned int mask, bool is_split_mode) const override {
        auto flag = [&](unsigned int bit) { return (mask & bit) ? "[ВКЛ]" : "[ВЫКЛ]"; };
        std::cout << "\n=== НАСТРОЙКА ЛОГИРОВАНИЯ ===\n"
                  << "1 - Информация о программе: " << flag(1 << 0) << "\n"
                  << "2 - Информация об игре:     " << flag(1 << 1) << "\n"
                  << "3 - Ошибки программы:       " << flag(1 << 2) << "\n"
                  << "4 - Ошибки в игре:          " << flag(1 << 3) << "\n"
                  << "5 - Режим записи:           "
                  << (is_split_mode ? "[2 файла: info.log / error.log]" : "[1 файл: all.log]") << "\n"
                  << "6 - Включить всё\n"
                  << "7 - Выключить всё\n"
                  << "8 - Очистить файлы логов\n"
                  << "0 - Назад\n";
    }

    void draw_saves_list(const std::vector<std::string>& saves) const override {
        std::cout << "\n=== ДОСТУПНЫЕ СОХРАНЕНИЯ ===\n";
        for (size_t i = 0; i < saves.size(); ++i) {
            std::cout << (i + 1) << " - " << saves[i] << "\n";
        }
        std::cout << "0 - Отмена\n";
    }

    void draw_game_result(int result_code) const override {
        if (result_code == 0) {
            std::cout << "\n=== ПОБЕДА! Все уровни пройдены! ===\n";
        } else if (result_code == 1) {
            std::cout << "\n=== ПОРАЖЕНИЕ! Ваш робот уничтожен! ===\n";
        } else {
            std::cout << "\nВыход в главное меню...\n";
        }
    }

    void draw_message(const std::string& message) const override {
        std::cout << message << "\n";
    }

    void draw_prompt(const std::string& prompt) const override {
        std::cout << prompt << std::flush;
    }

    void draw_controls_warning(const std::string& config_path) const override {
        std::cout << "[ВНИМАНИЕ] Конфигурация управления ('" << config_path
                  << "') отсутствует или некорректна.\n"
                  << "Установлено управление по умолчанию: WASD (движение), E (способность), "
                  << "I (предмет), V (подсветка), F (конец хода), K (сохранить), L (загрузить), Q (выход).\n";
    }
};