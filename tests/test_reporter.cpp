#include "repository_reporter.h"
#include "test_support.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

using test_support::CoutCapture;
using test_support::make_repository;

TEST(T14_RepositoryReporter, PrintsAnalysisRowsAndSummary) {
    RepositoryReporter reporter;
    AnalysisOptions options;
    options.min_stars = 1000;
    options.sort_key = "stars";
    options.top_n = 5;
    const std::vector<Repository> selected{
        make_repository("alice", "alpha", 1500, 120, "C++")
    };

    CoutCapture capture;
    reporter.printAnalysis(100, options, selected);
    const std::string output = capture.str();

    EXPECT_NE(output.find("Repositories loaded: 100"), std::string::npos);
    EXPECT_NE(output.find("OWNER/NAME"), std::string::npos);
    EXPECT_NE(output.find("alice/alpha"), std::string::npos);
    EXPECT_NE(output.find("1500"), std::string::npos);
    EXPECT_NE(output.find("C++"), std::string::npos);
    EXPECT_NE(output.find("2026-01-01T00:00:00Z"), std::string::npos);
    EXPECT_NE(output.find("Selected repositories: 1"), std::string::npos);
}

TEST(T13_RepositoryReporter, ReportsWhenNoRepositoriesMatch) {
    RepositoryReporter reporter;
    AnalysisOptions options;
    const std::vector<Repository> selected;

    CoutCapture capture;
    reporter.printAnalysis(100, options, selected);

    EXPECT_NE(capture.str().find(
        "No repositories matched the analysis criteria."), std::string::npos);
    EXPECT_NE(capture.str().find("Selected repositories: 0"), std::string::npos);
}
