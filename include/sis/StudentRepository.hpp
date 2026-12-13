// StudentRepository.hpp - storage interface used by the CLI.
//
// The CLI only talks to this interface, so it can be tested with an
// in-memory implementation, while the real program uses PostgreSQL.
#pragma once

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "sis/Student.hpp"

namespace sis {

// Any database problem (connection, SQL, constraint).
class DatabaseError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// The student ID or e-mail address is already in use.
class DuplicateStudentError : public DatabaseError {
public:
    using DatabaseError::DatabaseError;
};

class StudentRepository {
public:
    virtual ~StudentRepository() = default;

    // Inserts a new student. Throws DuplicateStudentError if the ID or
    // e-mail already exists.
    virtual void add(const Student& student) = 0;

    // Returns all students ordered by ID.
    virtual std::vector<Student> list() = 0;

    // Returns the student with the given ID, if any.
    virtual std::optional<Student> find(int id) = 0;

    // Applies the set fields of `changes`. Returns false if no student
    // has this ID.
    virtual bool update(int id, const StudentUpdate& changes) = 0;

    // Deletes the student. Returns false if no student has this ID.
    virtual bool remove(int id) = 0;
};

}  // namespace sis
