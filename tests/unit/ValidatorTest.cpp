// Unit tests for input validation and normalisation.

#include <gtest/gtest.h>

#include <string>

#include "sis/Validator.hpp"

using sis::ValidationError;

TEST(ValidatorTest, AcceptsAndTrimsNames) {
    EXPECT_EQ(sis::validateName("  Ali  ", "name"), "Ali");
    EXPECT_EQ(sis::validateName("Ali Can", "name"), "Ali Can");
    EXPECT_EQ(sis::validateName("O'Neil", "surname"), "O'Neil");
    EXPECT_EQ(sis::validateName("Smith-Jones Jr.", "surname"), "Smith-Jones Jr.");
}

TEST(ValidatorTest, AcceptsTurkishLetters) {
    EXPECT_EQ(sis::validateName("Şükrü", "name"), "Şükrü");
    EXPECT_EQ(sis::validateName("Öztürk-Çelik", "surname"), "Öztürk-Çelik");
    EXPECT_EQ(sis::validateName("İğdır", "name"), "İğdır");
}

TEST(ValidatorTest, RejectsInvalidNames) {
    EXPECT_THROW(sis::validateName("", "name"), ValidationError);
    EXPECT_THROW(sis::validateName("   ", "name"), ValidationError);
    EXPECT_THROW(sis::validateName("Ali3", "name"), ValidationError);
    EXPECT_THROW(sis::validateName("-Ali", "name"), ValidationError);
    EXPECT_THROW(sis::validateName("Ali;DROP", "name"), ValidationError);
}

TEST(ValidatorTest, NameLengthIsCountedInCharacters) {
    EXPECT_NO_THROW(sis::validateName(std::string(50, 'a'), "name"));
    EXPECT_THROW(sis::validateName(std::string(51, 'a'), "name"), ValidationError);

    // 50 two-byte characters are 100 bytes but only 50 characters.
    std::string fiftyUmlauts;
    for (int i = 0; i < 50; ++i) fiftyUmlauts += "ü";
    EXPECT_NO_THROW(sis::validateName(fiftyUmlauts, "name"));
}

TEST(ValidatorTest, Utf8LengthCountsCharacters) {
    EXPECT_EQ(sis::utf8Length(""), 0u);
    EXPECT_EQ(sis::utf8Length("Ali"), 3u);
    EXPECT_EQ(sis::utf8Length("Şükrü"), 5u);
}

TEST(ValidatorTest, NormalisesDepartmentToUpperCase) {
    EXPECT_EQ(sis::validateDepartment("cse"), "CSE");
    EXPECT_EQ(sis::validateDepartment(" Me2 "), "ME2");
}

TEST(ValidatorTest, RejectsInvalidDepartments) {
    EXPECT_THROW(sis::validateDepartment("C"), ValidationError);
    EXPECT_THROW(sis::validateDepartment("CS E"), ValidationError);
    EXPECT_THROW(sis::validateDepartment("CS-E"), ValidationError);
    EXPECT_THROW(sis::validateDepartment(std::string(21, 'A')), ValidationError);
}

TEST(ValidatorTest, NormalisesEmailToLowerCase) {
    EXPECT_EQ(sis::validateEmail("  Ali@School.EDU "), "ali@school.edu");
    EXPECT_EQ(sis::validateEmail("o.neil+sis@mail.school.edu"), "o.neil+sis@mail.school.edu");
}

class InvalidEmailTest : public ::testing::TestWithParam<std::string> {};

TEST_P(InvalidEmailTest, IsRejected) {
    EXPECT_THROW(sis::validateEmail(GetParam()), ValidationError);
}

INSTANTIATE_TEST_SUITE_P(ValidatorTest, InvalidEmailTest,
                         ::testing::Values("", "ali.school.edu", "@school.edu", "ali@",
                                           "ali@school", "ali@@school.edu", "al..i@school.edu",
                                           ".ali@school.edu", "ali@school.c", "ali x@school.edu",
                                           "ali@-school.edu", "ali@school.e2"));

TEST(ValidatorTest, EmailErrorDoesNotRepeatTheAddress) {
    try {
        sis::validateEmail("secret.person@nowhere");
        FAIL() << "expected ValidationError";
    } catch (const ValidationError& e) {
        EXPECT_EQ(std::string(e.what()).find("secret"), std::string::npos);
    }
}

TEST(ValidatorTest, ValidateUpdateOnlyTouchesGivenFields) {
    sis::StudentUpdate changes;
    changes.department = "eee";
    const auto result = sis::validateUpdate(changes);
    EXPECT_EQ(result.department, std::optional<std::string>("EEE"));
    EXPECT_FALSE(result.name);
    EXPECT_FALSE(result.email);
}
