// Logger.hpp - appends operations and errors to a log file.
#pragma once

#include <fstream>
#include <string>

namespace sis {

// One line per event:
//   2026-12-13T14:02:11Z INFO  add id=1001: ok
//   2026-12-13T14:02:15Z ERROR add id=1001: a student with this ID already exists
//
// An empty path, or a file that cannot be opened, disables logging so the
// CLI keeps working (the error is still printed to the user).
class Logger {
public:
    explicit Logger(const std::string& path = "");

    bool enabled() const { return file_.is_open(); }

    void info(const std::string& message) { write("INFO ", message); }
    void error(const std::string& message) { write("ERROR", message); }

private:
    void write(const char* level, const std::string& message);

    std::ofstream file_;
};

}  // namespace sis
