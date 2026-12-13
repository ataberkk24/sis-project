// Logger.cpp - simple append-only file logger.

#include "sis/Logger.hpp"

#include <ctime>

namespace sis {
namespace {

// Current time in UTC, ISO 8601 (2026-12-13T14:02:11Z).
std::string utcTimestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm tm{};
    gmtime_r(&now, &tm);
    char buffer[32];
    std::strftime(buffer, sizeof buffer, "%Y-%m-%dT%H:%M:%SZ", &tm);
    return buffer;
}

}  // namespace

Logger::Logger(const std::string& path) {
    if (!path.empty()) {
        file_.open(path, std::ios::app);
    }
}

void Logger::write(const char* level, const std::string& message) {
    if (!file_.is_open()) {
        return;
    }
    file_ << utcTimestamp() << ' ' << level << ' ' << message << '\n';
    file_.flush();
}

}  // namespace sis
