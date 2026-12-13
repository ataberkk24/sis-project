# Tests (GoogleTest). Build with -DSIS_BUILD_TESTS=ON, run with ctest
# or ./scripts/test.sh (which also starts a temporary PostgreSQL).

find_package(GTest REQUIRED)
include(GoogleTest)

# Unit tests: no database needed.
add_executable(unit_tests
    unit/ValidatorTest.cpp
    unit/OptionParserTest.cpp
    unit/CliTest.cpp
    unit/LoggerTest.cpp
)
target_compile_options(unit_tests PRIVATE ${SIS_WARNINGS})
target_link_libraries(unit_tests PRIVATE sis_core GTest::gtest_main)
gtest_discover_tests(unit_tests TEST_PREFIX "unit." DISCOVERY_MODE PRE_TEST)

# Integration tests: need PostgreSQL through the PG* variables
# (PGHOST, PGPORT, PGUSER, PGPASSWORD, PGDATABASE); skipped otherwise.
add_executable(integration_tests
    integration/PostgresRepositoryTest.cpp
)
target_compile_options(integration_tests PRIVATE ${SIS_WARNINGS})
target_link_libraries(integration_tests PRIVATE sis_core GTest::gtest_main)
gtest_discover_tests(integration_tests TEST_PREFIX "integration." DISCOVERY_MODE PRE_TEST)
