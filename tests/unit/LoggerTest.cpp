// Unit tests for the file logger.

#include <gtest/gtest.h>

#include <cstdio>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>

#include "sis/Logger.hpp"

namespace {

std::string readFile(const std::string& path) {
    std::ifstream in(path);
    std::stringstream buffer;
    buffer << in.rdbuf();
    return buffer.str();
}

std::string tempPath(const std::string& name) {
    return ::testing::TempDir() + name;
}

}  // namespace

TEST(LoggerTest, WritesTimestampLevelAndMessage) {
    const std::string path = tempPath("sis_logger_test.log");
    std::remove(path.c_str());
    {
        sis::Logger logger(path);
        ASSERT_TRUE(logger.enabled());
        logger.info("add id=1001: ok");
        logger.error("delete id=9: not found");
    }
    const std::string content = readFile(path);
    const std::regex line1(R"(\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z INFO  add id=1001: ok\n)");
    const std::regex line2(R"(\d{4}-\d{2}-\d{2}T\d{2}:\d{2}:\d{2}Z ERROR delete id=9: not found\n)");
    EXPECT_TRUE(std::regex_search(content, line1)) << content;
    EXPECT_TRUE(std::regex_search(content, line2)) << content;
    std::remove(path.c_str());
}

TEST(LoggerTest, AppendsToExistingFile) {
    const std::string path = tempPath("sis_logger_append.log");
    std::remove(path.c_str());
    { sis::Logger(path).info("first"); }
    { sis::Logger(path).info("second"); }
    const std::string content = readFile(path);
    EXPECT_NE(content.find("first"), std::string::npos);
    EXPECT_NE(content.find("second"), std::string::npos);
    std::remove(path.c_str());
}

TEST(LoggerTest, EmptyOrUnwritablePathDisablesLogging) {
    sis::Logger none;
    EXPECT_FALSE(none.enabled());
    EXPECT_NO_THROW(none.info("ignored"));

    sis::Logger bad("/nonexistent-directory/sis.log");
    EXPECT_FALSE(bad.enabled());
    EXPECT_NO_THROW(bad.error("ignored"));
}
