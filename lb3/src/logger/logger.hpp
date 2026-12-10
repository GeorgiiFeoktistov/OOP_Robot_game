#pragma once

#include "i_logger.hpp"
#include "single_file_sink.hpp"
#include "../event_queue/event_queue.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <string>

template <typename SinkPolicy = SingleFileSink>
class Logger : public ILogger {
private:
    SinkPolicy sink_;
    unsigned int mask_;

    static std::string current_timestamp() {
        auto now = std::chrono::system_clock::now();
        std::time_t t = std::chrono::system_clock::to_time_t(now);
        std::tm local_tm{};
        localtime_r(&t, &local_tm);

        std::ostringstream oss;
        oss << std::put_time(&local_tm, "%Y-%m-%d %H:%M:%S");
        return oss.str();
    }

    static std::string level_tag(LogLevel level) {
        switch (level) {
            case LogLevel::kProgramInfo:  return "PROG_INFO";
            case LogLevel::kGameInfo:     return "GAME_INFO";
            case LogLevel::kProgramError: return "PROG_ERR";
            case LogLevel::kGameError:    return "GAME_ERR";
            default:                      return "UNKNOWN";
        }
    }

public:
    explicit Logger(unsigned int mask = static_cast<unsigned int>(LogLevel::kAll),
                    SinkPolicy sink = SinkPolicy())
        : sink_(std::move(sink))
        , mask_(mask)
    {}

    ~Logger() override = default;

    void set_mask(unsigned int mask) override {
        mask_ = mask;
    }

    unsigned int get_mask() const override {
        return mask_;
    }

    void toggle_level(LogLevel level) override {
        mask_ ^= static_cast<unsigned int>(level);
    }

    bool is_enabled(LogLevel level) const override {
        return (mask_ & static_cast<unsigned int>(level)) != 0;
    }

    void log(LogLevel level, const std::string& message) override {
        if (!is_enabled(level)) return;
        std::string line = "[" + current_timestamp() + "] [" + level_tag(level) + "] " + message;
        sink_.write(level, line);
    }

    void on_event(const Event& e) override {
        std::ostringstream oss;
        switch (e.type) {
            case EventType::kUnitSpawned:
                oss << "Юнит #" << e.actor_id << " появился в (" << e.target_h << ", " << e.target_w << ")";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kUnitDied:
                oss << "Юнит #" << e.target_id << " уничтожен (убийца #" << e.actor_id << ")";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kUnitMoved:
                oss << "Юнит #" << e.actor_id << " переместился в (" << e.target_h << ", " << e.target_w << ")";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kAttacked:
                oss << "Юнит #" << e.actor_id << " атаковал #" << e.target_id << " на " << e.value << " урона";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kHealed:
                oss << "Юнит #" << e.actor_id << " вылечил #" << e.target_id << " на " << e.value << " HP";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kXpReceived:
                oss << "Юнит #" << e.actor_id << " получил " << e.value << " XP";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kAbilityUsed:
                oss << "Юнит #" << e.actor_id << " использовал способность #" << e.value
                    << " (цель #" << e.target_id << ", клетка " << e.target_h << "," << e.target_w << ")";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kStatusApplied:
                oss << "На юнита #" << e.target_id << " наложен статус #" << e.value;
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kStatusExpired:
                oss << "У юнита #" << e.actor_id << " сработал/снялся статус #" << e.value;
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kCellStatusTriggered:
                oss << "Юнит #" << e.actor_id << " активировал статус клетки #" << e.value
                    << " в (" << e.target_h << ", " << e.target_w << ")";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kLevelUpAvailable:
                oss << "Юнит #" << e.actor_id << " повысил ранг до " << e.value;
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kUpgradeApplied:
                oss << "Юнит #" << e.actor_id << " выбрал/улучшил способность #" << e.value;
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kItemReceived:
                oss << "Юнит #" << e.actor_id << " получил предмет";
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kItemUsed:
                oss << "Юнит #" << e.actor_id << " использовал предмет #" << e.value;
                log(LogLevel::kGameInfo, oss.str());
                break;
            case EventType::kMoveError:
                oss << "Ошибка перемещения юнита #" << e.actor_id
                    << " в (" << e.target_h << ", " << e.target_w << "): недоступно или нет энергии";
                log(LogLevel::kGameError, oss.str());
                break;
            case EventType::kAbilityError:
                oss << "Ошибка способности юнита #" << e.actor_id
                    << " (цель " << e.target_h << "," << e.target_w << "): нелегитимная цель или нет энергии";
                log(LogLevel::kGameError, oss.str());
                break;
            case EventType::kSpawnError:
                oss << "Ошибка спавна юнита #" << e.actor_id
                    << " в (" << e.target_h << ", " << e.target_w << ")";
                log(LogLevel::kGameError, oss.str());
                break;
            case EventType::kGameError:
            case EventType::kUnknownId:
            case EventType::kUnknownGameAction:
            case EventType::kUnknownActionCommand:
                oss << "Игровая ошибка (код события " << static_cast<int>(e.type)
                    << ", юнит #" << e.actor_id << ")";
                log(LogLevel::kGameError, oss.str());
                break;
            default:
                break;
        }
    }
};