// Integration tests: PostgresStudentRepository against a real PostgreSQL.
//
// Connection settings come from the PG* environment variables; without
// PGHOST the tests are skipped. They work in a separate schema
// (sis_test) which is recreated for every test, so existing data in the
// public schema is never touched.

#include <gtest/gtest.h>

#include <pqxx/pqxx>

#include <cstdlib>
#include <memory>
#include <string>

#include "sis/PostgresStudentRepository.hpp"

namespace {

constexpr const char* kTestSchemaOptions = "options='-c search_path=sis_test'";

class PostgresRepositoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        if (std::getenv("PGHOST") == nullptr) {
            GTEST_SKIP() << "PGHOST not set - integration tests need PostgreSQL";
        }
        pqxx::connection admin;
        pqxx::work tx{admin};
        tx.exec("DROP SCHEMA IF EXISTS sis_test CASCADE");
        tx.exec("CREATE SCHEMA sis_test");
        tx.commit();

        repo = std::make_unique<sis::PostgresStudentRepository>(kTestSchemaOptions);
        repo->ensureSchema();
    }

    // Number of rows, read with a separate connection.
    int countRows() {
        pqxx::connection c{kTestSchemaOptions};
        pqxx::work tx{c};
        return tx.query_value<int>("SELECT count(*) FROM students");
    }

    static sis::Student ali() { return {1001, "Ali", "Yilmaz", "CSE", "ali@school.edu"}; }
    static sis::Student ayse() { return {1002, "Ayse", "Kaya", "EEE", "ayse@school.edu"}; }

    std::unique_ptr<sis::PostgresStudentRepository> repo;
};

}  // namespace

TEST_F(PostgresRepositoryTest, EnsureSchemaIsIdempotent) {
    EXPECT_NO_THROW(repo->ensureSchema());
    EXPECT_NO_THROW(repo->ensureSchema());
}

TEST_F(PostgresRepositoryTest, AddFindAndListInIdOrder) {
    repo->add(ayse());
    repo->add(ali());
    const auto all = repo->list();
    ASSERT_EQ(all.size(), 2u);
    EXPECT_EQ(all[0].id, 1001);
    EXPECT_EQ(all[1].id, 1002);

    const auto found = repo->find(1002);
    ASSERT_TRUE(found);
    EXPECT_EQ(found->name, "Ayse");
    EXPECT_EQ(found->email, "ayse@school.edu");
    EXPECT_FALSE(repo->find(9999));
}

TEST_F(PostgresRepositoryTest, DuplicateIdAndEmailAreRejected) {
    repo->add(ali());
    sis::Student sameId = ayse();
    sameId.id = 1001;
    sis::Student sameEmail = ayse();
    sameEmail.email = "ali@school.edu";
    EXPECT_THROW(repo->add(sameId), sis::DuplicateStudentError);
    EXPECT_THROW(repo->add(sameEmail), sis::DuplicateStudentError);
    EXPECT_EQ(countRows(), 1);
}

TEST_F(PostgresRepositoryTest, FailedInsertIsRolledBack) {
    sis::Student tooLong = ali();
    tooLong.name = std::string(60, 'a');  // exceeds VARCHAR(50)
    EXPECT_THROW(repo->add(tooLong), sis::DatabaseError);
    EXPECT_EQ(countRows(), 0);

    // The connection is still usable after the rollback.
    EXPECT_NO_THROW(repo->add(ali()));
    EXPECT_EQ(countRows(), 1);
}

TEST_F(PostgresRepositoryTest, PartialUpdate) {
    repo->add(ali());
    sis::StudentUpdate changes;
    changes.email = "ali.yilmaz@school.edu";
    EXPECT_TRUE(repo->update(1001, changes));
    const auto updated = repo->find(1001);
    ASSERT_TRUE(updated);
    EXPECT_EQ(updated->email, "ali.yilmaz@school.edu");
    EXPECT_EQ(updated->name, "Ali");
    EXPECT_FALSE(repo->update(9999, changes));
}

TEST_F(PostgresRepositoryTest, FailedUpdateChangesNothing) {
    repo->add(ali());
    repo->add(ayse());
    sis::StudentUpdate clash;
    clash.name = "Changed";
    clash.email = "ayse@school.edu";  // already used by 1002
    EXPECT_THROW(repo->update(1001, clash), sis::DuplicateStudentError);
    EXPECT_EQ(repo->find(1001)->name, "Ali");
}

TEST_F(PostgresRepositoryTest, RemoveDeletesOnlyThatStudent) {
    repo->add(ali());
    repo->add(ayse());
    EXPECT_TRUE(repo->remove(1001));
    EXPECT_FALSE(repo->remove(1001));
    EXPECT_EQ(countRows(), 1);
    EXPECT_TRUE(repo->find(1002));
}

TEST_F(PostgresRepositoryTest, ValuesAreParametersNotSql) {
    sis::Student s = ali();
    s.name = "x'); DROP TABLE students; --";
    repo->add(s);
    EXPECT_EQ(repo->find(1001)->name, "x'); DROP TABLE students; --");
    EXPECT_EQ(countRows(), 1);
}

TEST(PostgresConnectionTest, UnreachableServerGivesDatabaseError) {
    EXPECT_THROW(sis::PostgresStudentRepository("host=127.0.0.1 port=1 connect_timeout=2"),
                 sis::DatabaseError);
}
