cmake_minimum_required(VERSION 3.20)

project(github_crawler LANGUAGES CXX)

find_package(httplib CONFIG REQUIRED COMPONENTS OpenSSL)
find_package(nlohmann_json CONFIG REQUIRED)

add_executable(github_crawler
    src/main.cpp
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

target_compile_features(github_crawler PRIVATE cxx_std_20)

target_link_libraries(github_crawler PRIVATE
    httplib::httplib
    nlohmann_json::nlohmann_json
)
