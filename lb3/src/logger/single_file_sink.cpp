#include "single_file_sink.hpp"
#include <filesystem>
#include <fstream>

SingleFileSink::SingleFileSink(const std::string& file_path)
    : file_path_(file_path)
{}

void SingleFileSink::write(LogLevel, const std::string& formatted_line) const {
    namespace fs = std::filesystem;
    fs::path p(file_path_);
    if (p.has_parent_path()) {
        std::error_code ec;
        fs::create_directories(p.parent_path(), ec);
    }

    std::ofstream out(file_path_, std::ios::app);
    if (out.is_open()) {
        out << formatted_line << "\n";
    }
}