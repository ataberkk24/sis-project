// Unit tests for the CLI commands, using an in-memory repository instead
// of PostgreSQL.

#include <gtest/gtest.h>

#include <algorithm>
#include <map>
#include <sstream>

#include "sis/Cli.hpp"

namespace {

// Minimal StudentRepository kept in a std::map (ordered by ID).
class InMemoryRepository : public sis::StudentRepository {
public:
    void add(const sis::Student& s) override {
        if (students.count(s.id) != 0) {
            throw sis::DuplicateStudentError("a student with this ID already exists");
        }
        for (const auto& entry : students) {
            if (entry.second.email == s.email) {
                throw sis::DuplicateStudentError("a student with this e-mail already exists");
            }
        }
        students[s.id] = s;
    }
    std::vector<sis::Student> list() override {
        std::vector<sis::Student> all;
        for (const auto& entry : students) all.push_back(entry.second);
        return all;
    }
    std::optional<sis::Student> find(int id) override {
        const auto it = students.find(id);
        if (it == students.end()) return std::nullopt;
        return it->second;
    }
    bool update(int id, const sis::StudentUpdate& c) override {
        const auto it = students.find(id);
        if (it == students.end()) return false;
        if (c.name) it->second.name = *c.name;
        if (c.surname) it->second.surname = *c.surname;
        if (c.department) it->second.department = *c.department;
        if (c.email) it->second.email = *c.email;
        return true;
    }
    bool remove(int id) override { return students.erase(id) == 1; }

    std::map<int, sis::Student> students;
};

class CliTest : public ::testing::Test {
protected:
    int run(const std::vector<std::string>& args) {
        out.str("");
        err.str("");
        sis::Cli cli([this]() -> sis::StudentRepository& { return repo; }, "9.9.9", out, err,
                     logger);
        return cli.run(args);
    }

    int addAli() {
        return run({"add", "--id", "1001", "--name", "Ali", "--surname", "Yilmaz", "--dept",
                    "cse", "--email", "Ali@School.edu"});
    }

    InMemoryRepository repo;
    sis::Logger logger;  // disabled (no file)
    std::ostringstream out;
    std::ostringstream err;
};

}  // namespace

TEST_F(CliTest, AddStoresNormalisedStudent) {
    EXPECT_EQ(addAli(), sis::kExitOk);
    EXPECT_EQ(out.str(), "Student 1001 added.\n");
    ASSERT_EQ(repo.students.count(1001), 1u);
    EXPECT_EQ(repo.students[1001].department, "CSE");
    EXPECT_EQ(repo.students[1001].email, "ali@school.edu");
}

TEST_F(CliTest, ListShowsTableAndCount) {
    addAli();
    EXPECT_EQ(run({"list"}), sis::kExitOk);
    EXPECT_NE(out.str().find("ID    NAME  SURNAME  DEPT  EMAIL"), std::string::npos);
    EXPECT_NE(out.str().find("1001  Ali   Yilmaz   CSE   ali@school.edu"), std::string::npos);
    EXPECT_NE(out.str().find("1 student\n"), std::string::npos);
}

TEST_F(CliTest, ListOnEmptyRepository) {
    EXPECT_EQ(run({"list"}), sis::kExitOk);
    EXPECT_EQ(out.str(), "No students found.\n");
}

TEST_F(CliTest, UpdateChangesOnlyGivenFields) {
    addAli();
    EXPECT_EQ(run({"update", "--id", "1001", "--email", "ali.yilmaz@school.edu"}), sis::kExitOk);
    EXPECT_EQ(repo.students[1001].email, "ali.yilmaz@school.edu");
    EXPECT_EQ(repo.students[1001].name, "Ali");
}

TEST_F(CliTest, DeleteRemovesStudent) {
    addAli();
    EXPECT_EQ(run({"delete", "--id", "1001"}), sis::kExitOk);
    EXPECT_EQ(out.str(), "Student 1001 deleted.\n");
    EXPECT_TRUE(repo.students.empty());
}

TEST_F(CliTest, UnknownIdGivesNotFound) {
    EXPECT_EQ(run({"update", "--id", "9999", "--name", "X"}), sis::kExitNotFound);
    EXPECT_EQ(run({"delete", "--id", "9999"}), sis::kExitNotFound);
    EXPECT_NE(err.str().find("no student with ID 9999"), std::string::npos);
}

TEST_F(CliTest, DuplicateGivesConflict) {
    addAli();
    EXPECT_EQ(addAli(), sis::kExitConflict);
    EXPECT_NE(err.str().find("already exists"), std::string::npos);
}

TEST_F(CliTest, UsageErrors) {
    EXPECT_EQ(run({}), sis::kExitUsage);
    EXPECT_EQ(run({"foo"}), sis::kExitUsage);
    EXPECT_EQ(run({"add", "--id", "1001"}), sis::kExitUsage);
    EXPECT_EQ(run({"add", "--id", "abc", "--name", "A", "--surname", "B", "--dept", "CS",
                   "--email", "a@b.co"}),
              sis::kExitUsage);
    EXPECT_EQ(run({"update", "--id", "1001"}), sis::kExitUsage);
    EXPECT_EQ(run({"delete", "--id", "0"}), sis::kExitUsage);
    EXPECT_EQ(run({"list", "extra"}), sis::kExitUsage);
}

TEST_F(CliTest, InvalidInputIsRejectedBeforeStorage) {
    EXPECT_EQ(run({"add", "--id", "1002", "--name", "Ali3", "--surname", "X", "--dept", "CSE",
                   "--email", "a@school.edu"}),
              sis::kExitUsage);
    EXPECT_NE(err.str().find("Invalid input"), std::string::npos);
    EXPECT_TRUE(repo.students.empty());
}

TEST_F(CliTest, HelpAndVersionDoNotNeedTheDatabase) {
    bool repositoryUsed = false;
    sis::Cli cli(
        [&]() -> sis::StudentRepository& {
            repositoryUsed = true;
            return repo;
        },
        "9.9.9", out, err, logger);
    EXPECT_EQ(cli.run({"--version"}), sis::kExitOk);
    EXPECT_EQ(out.str(), "sis 9.9.9\n");
    EXPECT_EQ(cli.run({"--help"}), sis::kExitOk);
    EXPECT_FALSE(repositoryUsed);
}

TEST_F(CliTest, DatabaseErrorGivesExitCode4) {
    sis::Cli cli([]() -> sis::StudentRepository& { throw sis::DatabaseError("connection refused"); },
                 "9.9.9", out, err, logger);
    EXPECT_EQ(cli.run({"list"}), sis::kExitDatabase);
    EXPECT_NE(err.str().find("Database error: connection refused"), std::string::npos);
}
