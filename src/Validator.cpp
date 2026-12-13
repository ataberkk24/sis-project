// Validator.cpp - input validation rules.

#include "sis/Validator.hpp"

#include <algorithm>
#include <cctype>

namespace sis {
namespace {

bool isAsciiAlpha(unsigned char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
bool isAsciiDigit(unsigned char c) { return c >= '0' && c <= '9'; }

std::string trim(const std::string& value) {
    const auto first = value.find_first_not_of(" \t");
    if (first == std::string::npos) {
        return {};
    }
    const auto last = value.find_last_not_of(" \t");
    return value.substr(first, last - first + 1);
}

std::string toLower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

std::string toUpper(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return value;
}

bool isEmailLocalChar(unsigned char c) {
    return isAsciiAlpha(c) || isAsciiDigit(c) || c == '.' || c == '_' || c == '%' ||
           c == '+' || c == '-';
}

bool isDomainChar(unsigned char c) {
    return isAsciiAlpha(c) || isAsciiDigit(c) || c == '.' || c == '-';
}

}  // namespace

std::size_t utf8Length(const std::string& value) {
    // UTF-8 continuation bytes (10xxxxxx) do not start a new character.
    return static_cast<std::size_t>(std::count_if(value.begin(), value.end(), [](char c) {
        return (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    }));
}

std::string validateName(const std::string& value, const std::string& field) {
    const std::string name = trim(value);
    if (name.empty()) {
        throw ValidationError(field + " must not be empty");
    }
    if (utf8Length(name) > kMaxNameLength) {
        throw ValidationError(field + " must be at most " + std::to_string(kMaxNameLength) +
                              " characters");
    }
    for (const char ch : name) {
        const auto c = static_cast<unsigned char>(ch);
        const bool allowed = isAsciiAlpha(c) || c >= 0x80 || c == ' ' || c == '\'' ||
                             c == '-' || c == '.';
        if (!allowed) {
            throw ValidationError(field + " may only contain letters, spaces, ' - and .");
        }
    }
    if (!isAsciiAlpha(static_cast<unsigned char>(name.front())) &&
        static_cast<unsigned char>(name.front()) < 0x80) {
        throw ValidationError(field + " must start with a letter");
    }
    return name;
}

std::string validateDepartment(const std::string& value) {
    const std::string dept = trim(value);
    if (dept.size() < kMinDeptLength || dept.size() > kMaxDeptLength) {
        throw ValidationError("department must be " + std::to_string(kMinDeptLength) + "-" +
                              std::to_string(kMaxDeptLength) + " characters");
    }
    for (const char ch : dept) {
        const auto c = static_cast<unsigned char>(ch);
        if (!isAsciiAlpha(c) && !isAsciiDigit(c)) {
            throw ValidationError("department may only contain letters and digits");
        }
    }
    return toUpper(dept);
}

std::string validateEmail(const std::string& value) {
    const std::string email = toLower(trim(value));
    // The value is not repeated in the message: messages are also logged
    // and the log must not contain personal data.
    const std::string invalid = "invalid e-mail address (expected name@domain.tld)";

    if (email.empty() || email.size() > kMaxEmailLength) {
        throw ValidationError("e-mail must be 1-" + std::to_string(kMaxEmailLength) +
                              " characters");
    }
    const auto at = email.find('@');
    if (at == std::string::npos || at == 0 || email.find('@', at + 1) != std::string::npos) {
        throw ValidationError(invalid);
    }
    const std::string local = email.substr(0, at);
    const std::string domain = email.substr(at + 1);

    if (!std::all_of(local.begin(), local.end(),
                     [](char c) { return isEmailLocalChar(static_cast<unsigned char>(c)); }) ||
        local.front() == '.' || local.back() == '.' || local.find("..") != std::string::npos) {
        throw ValidationError(invalid);
    }

    const auto lastDot = domain.rfind('.');
    if (domain.empty() || lastDot == std::string::npos || lastDot == 0 ||
        domain.find("..") != std::string::npos || domain.front() == '-' ||
        !std::all_of(domain.begin(), domain.end(),
                     [](char c) { return isDomainChar(static_cast<unsigned char>(c)); })) {
        throw ValidationError(invalid);
    }
    const std::string tld = domain.substr(lastDot + 1);
    if (tld.size() < 2 || !std::all_of(tld.begin(), tld.end(), [](char c) {
            return isAsciiAlpha(static_cast<unsigned char>(c));
        })) {
        throw ValidationError(invalid);
    }
    return email;
}

Student validateStudent(const Student& student) {
    Student result = student;
    result.name = validateName(student.name, "name");
    result.surname = validateName(student.surname, "surname");
    result.department = validateDepartment(student.department);
    result.email = validateEmail(student.email);
    return result;
}

StudentUpdate validateUpdate(const StudentUpdate& changes) {
    StudentUpdate result;
    if (changes.name) result.name = validateName(*changes.name, "name");
    if (changes.surname) result.surname = validateName(*changes.surname, "surname");
    if (changes.department) result.department = validateDepartment(*changes.department);
    if (changes.email) result.email = validateEmail(*changes.email);
    return result;
}

}  // namespace sis
