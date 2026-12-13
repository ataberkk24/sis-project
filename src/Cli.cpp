// Cli.cpp - command-line interface of the Student Information System.

#include "sis/Cli.hpp"

#include "sis/Validator.hpp"

#include <algorithm>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <ostream>
#include <utility>

namespace sis {
namespace {

const std::vector<std::string> kAllFields = {"id", "name", "surname", "dept", "email"};

// Converts the --id value; IDs are positive integers.
int parseId(const std::string& text) {
    if (text.empty() || text.find_first_not_of("0123456789") != std::string::npos) {
        throw UsageError("--id must be a positive integer, got '" + text + "'");
    }
    errno = 0;
    const long value = std::strtol(text.c_str(), nullptr, 10);
    if (errno == ERANGE || value <= 0 || value > INT_MAX) {
        throw UsageError("--id must be between 1 and " + std::to_string(INT_MAX));
    }
    return static_cast<int>(value);
}

const std::string& require(const std::map<std::string, std::string>& options,
                           const std::string& key) {
    const auto it = options.find(key);
    if (it == options.end()) {
        throw UsageError("missing required option --" + key);
    }
    return it->second;
}

std::optional<std::string> optional(const std::map<std::string, std::string>& options,
                                    const std::string& key) {
    const auto it = options.find(key);
    if (it == options.end()) {
        return std::nullopt;
    }
    return it->second;
}

// Writes `text` padded with spaces to `width` characters. Widths are
// counted in UTF-8 characters so names like "Şükrü" stay aligned.
void cell(std::ostream& os, const std::string& text, std::size_t width) {
    os << text << std::string(width - std::min(width, utf8Length(text)) + 2, ' ');
}

void printTable(std::ostream& os, const std::vector<Student>& students) {
    std::size_t wId = 2, wName = 4, wSurname = 7, wDept = 4;
    for (const auto& s : students) {
        wId = std::max(wId, std::to_string(s.id).size());
        wName = std::max(wName, utf8Length(s.name));
        wSurname = std::max(wSurname, utf8Length(s.surname));
        wDept = std::max(wDept, utf8Length(s.department));
    }
    const auto row = [&](const std::string& id, const std::string& name,
                         const std::string& surname, const std::string& dept,
                         const std::string& email) {
        cell(os, id, wId);
        cell(os, name, wName);
        cell(os, surname, wSurname);
        cell(os, dept, wDept);
        os << email << '\n';
    };
    row("ID", "NAME", "SURNAME", "DEPT", "EMAIL");
    for (const auto& s : students) {
        row(std::to_string(s.id), s.name, s.surname, s.department, s.email);
    }
}

}  // namespace

std::map<std::string, std::string> parseOptions(const std::vector<std::string>& args,
                                                const std::vector<std::string>& allowed) {
    std::map<std::string, std::string> options;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg.size() < 3 || arg.compare(0, 2, "--") != 0) {
            throw UsageError("unexpected argument '" + arg + "'");
        }
        std::string key = arg.substr(2);
        std::string value;
        const auto eq = key.find('=');
        if (eq != std::string::npos) {
            value = key.substr(eq + 1);
            key.erase(eq);
        } else {
            if (i + 1 >= args.size()) {
                throw UsageError("option --" + key + " needs a value");
            }
            value = args[++i];
        }
        if (std::find(allowed.begin(), allowed.end(), key) == allowed.end()) {
            throw UsageError("unknown option --" + key);
        }
        if (!options.emplace(key, value).second) {
            throw UsageError("option --" + key + " given more than once");
        }
    }
    return options;
}

Cli::Cli(RepositoryProvider provider, std::string version, std::ostream& out,
         std::ostream& err, Logger& logger)
    : provider_(std::move(provider)),
      version_(std::move(version)),
      out_(out),
      err_(err),
      logger_(logger) {}

void Cli::printUsage(std::ostream& os) const {
    os << "Usage: sis <command> [options]\n"
          "\n"
          "Commands:\n"
          "  add     --id <id> --name <name> --surname <surname> --dept <dept> --email <email>\n"
          "  list\n"
          "  update  --id <id> [--name ..] [--surname ..] [--dept ..] [--email ..]\n"
          "  delete  --id <id>\n"
          "\n"
          "Options:\n"
          "  -h, --help      Show this help message\n"
          "  -v, --version   Show version information\n"
          "\n"
          "Exit codes: 0 ok, 1 usage error, 2 not found, 3 already exists,\n"
          "            4 database error, 5 unexpected error\n";
}

int Cli::run(const std::vector<std::string>& args) {
    if (args.empty()) {
        printUsage(err_);
        return kExitUsage;
    }
    const std::string& command = args.front();
    const std::vector<std::string> rest(args.begin() + 1, args.end());

    try {
        if (command == "-h" || command == "--help" || command == "help") {
            printUsage(out_);
            return kExitOk;
        }
        if (command == "-v" || command == "--version") {
            out_ << "sis " << version_ << '\n';
            return kExitOk;
        }
        if (command == "add") return add(rest);
        if (command == "list") return list(rest);
        if (command == "update") return update(rest);
        if (command == "delete") return remove(rest);

        throw UsageError("unknown command '" + command + "'");
    } catch (const UsageError& e) {
        logger_.error(command + ": usage error: " + e.what());
        err_ << "Error: " << e.what() << "\nRun 'sis --help' for usage.\n";
        return kExitUsage;
    } catch (const ValidationError& e) {
        logger_.error(command + ": invalid input: " + e.what());
        err_ << "Invalid input: " << e.what() << '\n';
        return kExitUsage;
    } catch (const DuplicateStudentError& e) {
        logger_.error(command + ": " + e.what());
        err_ << "Error: " << e.what() << '\n';
        return kExitConflict;
    } catch (const DatabaseError& e) {
        logger_.error(command + ": database error: " + e.what());
        err_ << "Database error: " << e.what() << '\n';
        return kExitDatabase;
    } catch (const std::exception& e) {
        logger_.error(command + ": unexpected error: " + e.what());
        err_ << "Unexpected error: " << e.what() << '\n';
        return kExitInternal;
    }
}

int Cli::add(const std::vector<std::string>& args) {
    const auto options = parseOptions(args, kAllFields);
    Student s;
    s.id = parseId(require(options, "id"));
    s.name = require(options, "name");
    s.surname = require(options, "surname");
    s.department = require(options, "dept");
    s.email = require(options, "email");
    s = validateStudent(s);

    provider_().add(s);
    logger_.info("add id=" + std::to_string(s.id) + ": ok");
    out_ << "Student " << s.id << " added.\n";
    return kExitOk;
}

int Cli::list(const std::vector<std::string>& args) {
    parseOptions(args, {});
    const auto students = provider_().list();
    logger_.info("list: " + std::to_string(students.size()) + " students");
    if (students.empty()) {
        out_ << "No students found.\n";
        return kExitOk;
    }
    printTable(out_, students);
    out_ << students.size() << (students.size() == 1 ? " student\n" : " students\n");
    return kExitOk;
}

int Cli::update(const std::vector<std::string>& args) {
    const auto options = parseOptions(args, kAllFields);
    const int id = parseId(require(options, "id"));
    StudentUpdate changes;
    changes.name = optional(options, "name");
    changes.surname = optional(options, "surname");
    changes.department = optional(options, "dept");
    changes.email = optional(options, "email");
    if (changes.empty()) {
        throw UsageError("update needs at least one of --name, --surname, --dept, --email");
    }
    changes = validateUpdate(changes);

    if (!provider_().update(id, changes)) {
        logger_.error("update id=" + std::to_string(id) + ": not found");
        err_ << "Error: no student with ID " << id << '\n';
        return kExitNotFound;
    }
    logger_.info("update id=" + std::to_string(id) + ": ok");
    out_ << "Student " << id << " updated.\n";
    return kExitOk;
}

int Cli::remove(const std::vector<std::string>& args) {
    const auto options = parseOptions(args, {"id"});
    const int id = parseId(require(options, "id"));

    if (!provider_().remove(id)) {
        logger_.error("delete id=" + std::to_string(id) + ": not found");
        err_ << "Error: no student with ID " << id << '\n';
        return kExitNotFound;
    }
    logger_.info("delete id=" + std::to_string(id) + ": ok");
    out_ << "Student " << id << " deleted.\n";
    return kExitOk;
}

}  // namespace sis
