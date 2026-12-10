#pragma once

#include "log_level.hpp"
#include "../i_ivent_listener.hpp"
#include <string>

class ILogger : public IEventListener {
public:
    ~ILogger() override = default;

    virtual void set_mask(unsigned int mask) = 0;
    virtual unsigned int get_mask() const = 0;
    virtual void toggle_level(LogLevel level) = 0;
    virtual bool is_enabled(LogLevel level) const = 0;

    virtual void log(LogLevel level, const std::string& message) = 0;
};