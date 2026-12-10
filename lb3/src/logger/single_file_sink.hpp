#pragma once

#include "log_level.hpp"
#include <string>

class SingleFileSink {
private:
    std::string file_path_;

public:
    explicit SingleFileSink(const std::string& file_path = "logs/all.log");
    void write(LogLevel level, const std::string& formatted_line) const;
};