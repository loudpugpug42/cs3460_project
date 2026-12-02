#include "csv_repository_exporter.h"
#include "exporter_factory.h"
#include "json_repository_exporter.h"
#include "test_support.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

using test_support::TemporaryDirectory;
using test_support::make_repository;

TEST(T15_JsonRepositoryExporter, WritesExactlyTheSelectedRepositoriesAndAllFields) {
    TemporaryDirectory temporary;
    const auto path = temporary.path() / "selected.json";
    const std::vector<Repository> selected{
        make_repository("alice", "alpha", 1500, 120, "C++"),
        make_repository("bob", "beta", 900, 80, "Python")
    };

    JsonRepositoryExporter exporter;
    exporter.exportRepositories(selected, path);

    std::ifstream input(path);
    ASSERT_TRUE(input.good());
    test_support::json output;
    input >> output;

    ASSERT_TRUE(output.is_array());
    ASSERT_EQ(output.size(), selected.size());
    EXPECT_EQ(output[0]["owner"], selected[0].owner);
    EXPECT_EQ(output[0]["name"], selected[0].name);
    EXPECT_EQ(output[0]["description"], selected[0].description);
    EXPECT_EQ(output[0]["stars"], selected[0].stars);
    EXPECT_EQ(output[0]["forks"], selected[0].forks);
    EXPECT_EQ(output[0]["language"], selected[0].language);
    EXPECT_EQ(output[0]["size"], selected[0].size);
    EXPECT_EQ(output[0]["updated_at"], selected[0].updated_at);
    EXPECT_EQ(output[0]["url"], selected[0].url);
    EXPECT_EQ(output[0].size(), 9U);
    EXPECT_EQ(output[1]["owner"], "bob");
}

TEST(T16_CsvRepositoryExporter, EscapesCommasQuotesAndNewlinesAndWritesAllFields) {
    TemporaryDirectory temporary;
    const auto path = temporary.path() / "selected.csv";
    Repository special = make_repository(
        "Example, Inc.", "quoted", 42, 7, "C++", "2026-11-01T00:00:00Z",
        "A \"quoted\", description\ncontinued on another line");

    CsvRepositoryExporter exporter;
    exporter.exportRepositories({special}, path);

    std::ifstream input(path, std::ios::binary);
    ASSERT_TRUE(input.good());
    const std::string raw_contents(
        (std::istreambuf_iterator<char>(input)),
        std::istreambuf_iterator<char>());

    const std::string contents =
        test_support::normalize_line_endings(raw_contents);

    EXPECT_NE(contents.find(
        "owner,name,description,stars,forks,language,size,updated_at,url\n"),
        std::string::npos);
    EXPECT_NE(contents.find("\"Example, Inc.\""), std::string::npos);
    EXPECT_NE(contents.find(
        "\"A \"\"quoted\"\", description\ncontinued on another line\""),
        std::string::npos);
    EXPECT_NE(contents.find("https://github.com/Example, Inc./quoted"),
              std::string::npos);
}

TEST(T17_ExporterFactory, CreatesJsonAndCsvExportersAndRejectsUnknownFormat) {
    const auto json_exporter = ExporterFactory::create("json");
    const auto csv_exporter = ExporterFactory::create("csv");

    ASSERT_NE(json_exporter, nullptr);
    ASSERT_NE(csv_exporter, nullptr);
    EXPECT_NE(dynamic_cast<JsonRepositoryExporter*>(json_exporter.get()), nullptr);
    EXPECT_NE(dynamic_cast<CsvRepositoryExporter*>(csv_exporter.get()), nullptr);
    EXPECT_THROW(ExporterFactory::create("xml"), std::invalid_argument);
}


TEST(T13_EmptyExporters, WriteEmptyJsonArrayAndCsvHeader) {
    TemporaryDirectory temporary;
    const auto json_path = temporary.path() / "empty.json";
    const auto csv_path = temporary.path() / "empty.csv";
    const std::vector<Repository> empty;

    JsonRepositoryExporter json_exporter;
    CsvRepositoryExporter csv_exporter;
    json_exporter.exportRepositories(empty, json_path);
    csv_exporter.exportRepositories(empty, csv_path);

    std::ifstream json_input(json_path);
    test_support::json json_output;
    json_input >> json_output;
    ASSERT_TRUE(json_output.is_array());
    EXPECT_TRUE(json_output.empty());

    std::ifstream csv_input(csv_path, std::ios::binary);
    const std::string raw_csv_contents(
        (std::istreambuf_iterator<char>(csv_input)),
        std::istreambuf_iterator<char>());

    const std::string csv_contents =
        test_support::normalize_line_endings(raw_csv_contents);

    EXPECT_EQ(csv_contents,
        "owner,name,description,stars,forks,language,size,updated_at,url\n");
}
