// PostgresStudentRepository.cpp - PostgreSQL access through libpqxx.

#include "sis/PostgresStudentRepository.hpp"

#include <pqxx/pqxx>

#include <string>
#include <utility>
#include <vector>

namespace sis {
namespace {

// Parameterized query that works with libpqxx 7.8 (Ubuntu 24.04, Docker
// image, CI) and 7.9+ (newer Ubuntu), where exec_params is deprecated.
pqxx::result execParams(pqxx::work& tx, const std::string& sql,
                        const pqxx::params& params) {
#if PQXX_VERSION_MAJOR > 7 || (PQXX_VERSION_MAJOR == 7 && PQXX_VERSION_MINOR >= 9)
    return tx.exec(sql, params);
#else
    return tx.exec_params(sql, params);
#endif
}

Student rowToStudent(const pqxx::row& row) {
    Student s;
    s.id = row["id"].as<int>();
    s.name = row["name"].as<std::string>();
    s.surname = row["surname"].as<std::string>();
    s.department = row["department"].as<std::string>();
    s.email = row["email"].as<std::string>();
    return s;
}

// libpq messages end with a newline; drop trailing whitespace.
std::string trimmed(const char* message) {
    std::string text = message;
    const auto end = text.find_last_not_of(" \t\r\n");
    text.erase(end == std::string::npos ? 0 : end + 1);
    return text;
}

// Rolls back without letting a second error hide the first one.
void rollback(pqxx::work& tx) noexcept {
    try {
        tx.abort();
    } catch (...) {
    }
}

constexpr const char* kCreateTable = R"sql(
    CREATE TABLE IF NOT EXISTS students (
        id          INTEGER      PRIMARY KEY CHECK (id > 0),
        name        VARCHAR(50)  NOT NULL,
        surname     VARCHAR(50)  NOT NULL,
        department  VARCHAR(20)  NOT NULL,
        email       VARCHAR(100) NOT NULL UNIQUE,
        created_at  TIMESTAMPTZ  NOT NULL DEFAULT now(),
        updated_at  TIMESTAMPTZ  NOT NULL DEFAULT now()
    )
)sql";

}  // namespace

PostgresStudentRepository::PostgresStudentRepository(const std::string& conninfo) {
    try {
        conn_ = std::make_unique<pqxx::connection>(conninfo);
    } catch (const pqxx::failure& e) {
        throw DatabaseError("cannot connect to the database: " + trimmed(e.what()));
    }
}

PostgresStudentRepository::~PostgresStudentRepository() = default;

template <typename Work>
auto PostgresStudentRepository::inTransaction(const char* action, Work&& work) {
    pqxx::work tx{*conn_};
    try {
        auto result = std::forward<Work>(work)(tx);
        tx.commit();
        return result;
    } catch (const pqxx::unique_violation& e) {
        rollback(tx);
        const std::string what = e.what();
        if (what.find("students_email_key") != std::string::npos) {
            throw DuplicateStudentError("a student with this e-mail already exists");
        }
        throw DuplicateStudentError("a student with this ID already exists");
    } catch (const pqxx::failure& e) {
        rollback(tx);
        throw DatabaseError(std::string(action) + " failed: " + trimmed(e.what()));
    } catch (...) {
        rollback(tx);
        throw;
    }
}

void PostgresStudentRepository::ensureSchema() {
    inTransaction("create schema", [](pqxx::work& tx) {
        tx.exec(kCreateTable);
        return true;
    });
}

void PostgresStudentRepository::add(const Student& s) {
    inTransaction("add student", [&s](pqxx::work& tx) {
        execParams(tx,
                   "INSERT INTO students (id, name, surname, department, email) "
                   "VALUES ($1, $2, $3, $4, $5)",
                   pqxx::params{s.id, s.name, s.surname, s.department, s.email});
        return true;
    });
}

std::vector<Student> PostgresStudentRepository::list() {
    return inTransaction("list students", [](pqxx::work& tx) {
        std::vector<Student> students;
        const pqxx::result rows = tx.exec(
            "SELECT id, name, surname, department, email FROM students ORDER BY id");
        students.reserve(static_cast<std::size_t>(rows.size()));
        for (const auto& row : rows) {
            students.push_back(rowToStudent(row));
        }
        return students;
    });
}

std::optional<Student> PostgresStudentRepository::find(int id) {
    return inTransaction("find student", [id](pqxx::work& tx) -> std::optional<Student> {
        const pqxx::result rows = execParams(
            tx, "SELECT id, name, surname, department, email FROM students WHERE id = $1",
            pqxx::params{id});
        if (rows.empty()) {
            return std::nullopt;
        }
        return rowToStudent(rows[0]);
    });
}

bool PostgresStudentRepository::update(int id, const StudentUpdate& changes) {
    if (changes.empty()) {
        return find(id).has_value();
    }
    return inTransaction("update student", [id, &changes](pqxx::work& tx) {
        // Build "SET col = $n, ..." only for the fields that were given.
        std::string sql = "UPDATE students SET ";
        pqxx::params params;
        int index = 0;
        const auto set = [&](const char* column, const std::optional<std::string>& value) {
            if (value) {
                sql += column;
                sql += " = $" + std::to_string(++index) + ", ";
                params.append(*value);
            }
        };
        set("name", changes.name);
        set("surname", changes.surname);
        set("department", changes.department);
        set("email", changes.email);
        sql += "updated_at = now() WHERE id = $" + std::to_string(++index);
        params.append(id);

        return execParams(tx, sql, params).affected_rows() == 1;
    });
}

bool PostgresStudentRepository::remove(int id) {
    return inTransaction("delete student", [id](pqxx::work& tx) {
        return execParams(tx, "DELETE FROM students WHERE id = $1", pqxx::params{id})
                   .affected_rows() == 1;
    });
}

}  // namespace sis
