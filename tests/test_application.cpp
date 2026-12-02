#include "json_repository_exporter.h"
#include "repository_application.h"
#include "test_support.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

using test_support::CoutCapture;
using test_support::TemporaryDirectory;
using test_support::make_repository;

TEST(T5_RepositoryApplication, CollectionPersistsApiResultsToDataset) {
    test_support::LocalHttpServer server([](httplib::Server& http) {
        http.Get("/search/repositories",
            [](const httplib::Request&, httplib::Response& response) {
                response.set_content(
                    test_support::valid_api_response(), "application/json");
            });
    });

    TemporaryDirectory temporary;
    const auto dataset_path = temporary.path() / "repositories.json";
    RepositoryApplication application(server.base_url());
    SearchOptions options;
    options.query = "stars:>0";
    options.count = 2;

    int result = -1;
    {
        CoutCapture capture;
        result = application.collect(options, dataset_path);
        EXPECT_NE(capture.str().find("Repositories collected: 2"),
                  std::string::npos);
    }

    EXPECT_EQ(result, 0);
    ASSERT_TRUE(std::filesystem::exists(dataset_path));
    std::ifstream input(dataset_path);
    test_support::json output;
    input >> output;
    ASSERT_TRUE(output.is_array());
    ASSERT_EQ(output.size(), 2U);
    EXPECT_EQ(output[0]["owner"], "alice");
    EXPECT_EQ(output[1]["name"], "beta");
}

TEST(T18_RepositoryApplication, LocalAnalysisReportsAndExportsSameSelectedRows) {
    TemporaryDirectory temporary;
    const auto input_path = temporary.path() / "repositories.json";
    const auto output_path = temporary.path() / "selected.json";

    const std::vector<Repository> repositories{
        make_repository("org", "cpp-low-forks", 1800, 30, "C++"),
        make_repository("org", "cpp-high-forks", 2100, 90, "C++"),
        make_repository("org", "python", 5000, 500, "Python")
    };
    test_support::write_dataset(input_path, repositories);

    // A deliberately unreachable API URL proves this local workflow does not
    // need or make a GitHub request.
    RepositoryApplication application("http://127.0.0.1:1");
    AnalysisOptions options;
    options.min_stars = 1000;
    options.language = "C++";
    options.sort_key = "forks";
    options.top_n = 1;

    int result = -1;
    std::string report;
    {
        CoutCapture capture;
        result = application.analyze(options, input_path, "json", output_path);
        report = capture.str();
    }

    EXPECT_EQ(result, 0);
    EXPECT_NE(report.find("Repositories loaded: 3"), std::string::npos);
    EXPECT_NE(report.find("org/cpp-high-forks"), std::string::npos);
    EXPECT_EQ(report.find("org/python"), std::string::npos);

    std::ifstream input(output_path);
    ASSERT_TRUE(input.good());
    test_support::json output;
    input >> output;
    ASSERT_TRUE(output.is_array());
    ASSERT_EQ(output.size(), 1U);
    EXPECT_EQ(output[0]["name"], "cpp-high-forks");
}
