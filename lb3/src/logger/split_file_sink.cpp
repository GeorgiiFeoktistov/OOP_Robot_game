#include "split_file_sink.hpp"
#include <filesystem>
#include <fstream>

SplitFileSink::SplitFileSink(const std::string& info_path, const std::string& error_path)
    : info_path_(info_path)
    , error_path_(error_path)
{}

void SplitFileSink::append_line(const std::string& path, const std::string& line) {
    namespace fs = std::filesystem;
    fs::path p(path);
    if (p.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
    }

    std::ofstream out(path, std::ios::app);
    if (out.is_open()) {
        out << line << "\n";
    }
}

void SplitFileSink::write(LogLevel level, const std::string& formatted_line) const {
    if (level == LogLevel::kProgramError || level == LogLevel::kGameError) {
        append_line(error_path_, formatted_line);
    } else {
        append_line(info_path_, formatted_line);
    }
}