// Cli.hpp - command-line interface: parses arguments and runs commands.
#pragma once

#include <functional>
#include <iosfwd>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

#include "sis/Logger.hpp"
#include "sis/StudentRepository.hpp"

namespace sis {

// Exit codes returned by Cli::run.
enum ExitCode : int {
    kExitOk = 0,
    kExitUsage = 1,      // wrong command, option or value
    kExitNotFound = 2,   // no student with this ID
    kExitConflict = 3,   // ID or e-mail already in use
    kExitDatabase = 4,   // connection or other database error
    kExitInternal = 5,   // unexpected error (bug)
};

// Wrong command line (unknown option, missing value, ...).
class UsageError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Parses "--key value" and "--key=value" pairs. Only keys listed in
// `allowed` are accepted; each key may appear once.
std::map<std::string, std::string> parseOptions(const std::vector<std::string>& args,
                                                const std::vector<std::string>& allowed);

class Cli {
public:
    // Returns the repository; called only by commands that need data,
    // so --help and --version work without a database.
    using RepositoryProvider = std::function<StudentRepository&()>;

    // Every command and its result is written to `logger`.
    Cli(RepositoryProvider provider, std::string version, std::ostream& out,
        std::ostream& err, Logger& logger);

    // args = command-line arguments without the program name.
    int run(const std::vector<std::string>& args);

private:
    int add(const std::vector<std::string>& args);
    int list(const std::vector<std::string>& args);
    int update(const std::vector<std::string>& args);
    int remove(const std::vector<std::string>& args);
    void printUsage(std::ostream& os) const;

    RepositoryProvider provider_;
    std::string version_;
    std::ostream& out_;
    std::ostream& err_;
    Logger& logger_;
};

}  // namespace sis
