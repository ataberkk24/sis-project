// Unit tests for command-line option parsing.

#include <gtest/gtest.h>

#include "sis/Cli.hpp"

using sis::parseOptions;
using sis::UsageError;

namespace {
const std::vector<std::string> kAllowed = {"id", "name", "email"};
}

TEST(OptionParserTest, ParsesSpaceSeparatedValues) {
    const auto options = parseOptions({"--id", "1001", "--name", "Ali Can"}, kAllowed);
    EXPECT_EQ(options.at("id"), "1001");
    EXPECT_EQ(options.at("name"), "Ali Can");
}

TEST(OptionParserTest, ParsesEqualsSeparatedValues) {
    const auto options = parseOptions({"--id=1001", "--email=a=b@school.edu"}, kAllowed);
    EXPECT_EQ(options.at("id"), "1001");
    EXPECT_EQ(options.at("email"), "a=b@school.edu");
}

TEST(OptionParserTest, EmptyArgumentListGivesNoOptions) {
    EXPECT_TRUE(parseOptions({}, kAllowed).empty());
}

TEST(OptionParserTest, RejectsUnknownOption) {
    EXPECT_THROW(parseOptions({"--force", "yes"}, kAllowed), UsageError);
}

TEST(OptionParserTest, RejectsRepeatedOption) {
    EXPECT_THROW(parseOptions({"--id", "1", "--id", "2"}, kAllowed), UsageError);
}

TEST(OptionParserTest, RejectsOptionWithoutValue) {
    EXPECT_THROW(parseOptions({"--id"}, kAllowed), UsageError);
}

TEST(OptionParserTest, RejectsPositionalArgument) {
    EXPECT_THROW(parseOptions({"extra"}, kAllowed), UsageError);
    EXPECT_THROW(parseOptions({"-i", "1"}, kAllowed), UsageError);
}
