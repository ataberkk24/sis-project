// Validator.hpp - checks and normalises user input before it reaches
// the database.
#pragma once

#include <stdexcept>
#include <string>

#include "sis/Student.hpp"

namespace sis {

// Input that breaks a validation rule; the message says which one.
class ValidationError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

// Field limits (also enforced by the database schema).
constexpr std::size_t kMaxNameLength = 50;
constexpr std::size_t kMinDeptLength = 2;
constexpr std::size_t kMaxDeptLength = 20;
constexpr std::size_t kMaxEmailLength = 100;

// Number of characters (not bytes) in a UTF-8 string.
std::size_t utf8Length(const std::string& value);

// Each function returns the normalised value or throws ValidationError.
//
// name / surname : 1-50 characters; letters (UTF-8 allowed, e.g. "Şükrü"),
//                  spaces, apostrophes, hyphens and dots; trimmed
// department     : 2-20 ASCII letters or digits; stored in upper case
// email          : local@domain.tld with a restricted character set,
//                  at most 100 characters; stored in lower case
std::string validateName(const std::string& value, const std::string& field);
std::string validateDepartment(const std::string& value);
std::string validateEmail(const std::string& value);

// Validates and normalises every field of a new student.
Student validateStudent(const Student& student);

// Validates and normalises the fields that are set in an update.
StudentUpdate validateUpdate(const StudentUpdate& changes);

}  // namespace sis
