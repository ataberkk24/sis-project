// PostgresStudentRepository.hpp - StudentRepository backed by PostgreSQL.
#pragma once

#include <memory>
#include <string>

#include "sis/StudentRepository.hpp"

namespace pqxx {
class connection;
}

namespace sis {

class PostgresStudentRepository : public StudentRepository {
public:
    // Connects to PostgreSQL. An empty connection string makes libpq use
    // the standard PGHOST, PGPORT, PGDATABASE, PGUSER and PGPASSWORD
    // environment variables. Throws DatabaseError if it cannot connect.
    explicit PostgresStudentRepository(const std::string& conninfo = "");
    ~PostgresStudentRepository() override;

    PostgresStudentRepository(const PostgresStudentRepository&) = delete;
    PostgresStudentRepository& operator=(const PostgresStudentRepository&) = delete;

    // Creates the students table if it does not exist (safe to repeat).
    void ensureSchema();

    void add(const Student& student) override;
    std::vector<Student> list() override;
    std::optional<Student> find(int id) override;
    bool update(int id, const StudentUpdate& changes) override;
    bool remove(int id) override;

private:
    // Runs `work` in one transaction: commit on success, rollback on any
    // error. libpqxx errors are translated into DatabaseError types.
    template <typename Work>
    auto inTransaction(const char* action, Work&& work);

    std::unique_ptr<pqxx::connection> conn_;
};

}  // namespace sis
