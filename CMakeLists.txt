cmake_minimum_required(VERSION 3.20)

project(github_crawler LANGUAGES CXX)

include(CTest)

find_package(httplib CONFIG REQUIRED COMPONENTS OpenSSL)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(Threads REQUIRED)

add_library(github_crawler_core
    src/github_client.cpp
    src/repository_parser.cpp
    src/data_loader.cpp
    src/repository_analyzer.cpp
    src/repository_reporter.cpp
    src/json_repository_exporter.cpp
    src/csv_repository_exporter.cpp
    src/exporter_factory.cpp
    src/repository_application.cpp
)

target_include_directories(github_crawler_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

target_compile_features(github_crawler_core PUBLIC cxx_std_20)

target_link_libraries(github_crawler_core PUBLIC
    httplib::httplib
    nlohmann_json::nlohmann_json
)

add_executable(github_crawler src/main.cpp)
target_link_libraries(github_crawler PRIVATE github_crawler_core)

if(BUILD_TESTING)
    find_package(GTest CONFIG REQUIRED)

    add_executable(github_crawler_tests
        tests/test_github_client.cpp
        tests/test_repository_parser.cpp
        tests/test_data_loader.cpp
        tests/test_repository_analyzer.cpp
        tests/test_exporters.cpp
        tests/test_reporter.cpp
        tests/test_application.cpp
    )

    target_link_libraries(github_crawler_tests PRIVATE
        github_crawler_core
        GTest::gtest
        GTest::gtest_main
        Threads::Threads
    )

    include(GoogleTest)
    gtest_discover_tests(github_crawler_tests
        DISCOVERY_TIMEOUT 60
    )

    # T19 exercises the real executable's command-line error handling.
    set(CLI_FIXTURE "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/cli_repositories.json")

    add_test(NAME T19_CLI_MissingOptionValue
        COMMAND github_crawler --top)
    add_test(NAME T19_CLI_InvalidInteger
        COMMAND github_crawler --top not-a-number)
    add_test(NAME T19_CLI_InvalidSort
        COMMAND github_crawler --input "${CLI_FIXTURE}" --sort sideways)
    add_test(NAME T19_CLI_InvalidExportFormat
        COMMAND github_crawler --format xml)

    set_tests_properties(
        T19_CLI_MissingOptionValue
        T19_CLI_InvalidInteger
        T19_CLI_InvalidSort
        T19_CLI_InvalidExportFormat
        PROPERTIES WILL_FAIL TRUE
    )
endif()
