#pragma once

#include "log_level.hpp"
#include <string>

class SplitFileSink {
private:
    std::string info_path_;
    std::string error_path_;

    static void append_line(const std::string& path, const std::string& line);

public:
    SplitFileSink(const std::string& info_path = "logs/info.log",
                  const std::string& error_path = "logs/error.log");

    void write(LogLevel level, const std::string& formatted_line) const;
};