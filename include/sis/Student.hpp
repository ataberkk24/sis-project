// Student.hpp - student record and partial-update description.
#pragma once

#include <optional>
#include <string>

namespace sis {

// One row of the students table.
struct Student {
    int id{};
    std::string name;
    std::string surname;
    std::string department;
    std::string email;
};

// Fields to change in an update; unset fields keep their current value.
struct StudentUpdate {
    std::optional<std::string> name;
    std::optional<std::string> surname;
    std::optional<std::string> department;
    std::optional<std::string> email;

    bool empty() const {
        return !name && !surname && !department && !email;
    }
};

}  // namespace sis
