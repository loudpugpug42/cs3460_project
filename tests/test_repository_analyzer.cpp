#include "repository_analyzer.h"
#include "test_support.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>
#include <vector>

using test_support::make_repository;

TEST(T8_RepositoryAnalyzer, AppliesMinimumStarsBoundaryInclusively) {
    const std::vector<Repository> input{
        make_repository("alice", "below", 999, 10),
        make_repository("alice", "boundary", 1000, 20),
        make_repository("alice", "above", 1001, 30)
    };
    AnalysisOptions options;
    options.min_stars = 1000;

    const auto selected = RepositoryAnalyzer{}.analyze(input, options);

    ASSERT_EQ(selected.size(), 2U);
    EXPECT_EQ(selected[0].name, "above");
    EXPECT_EQ(selected[1].name, "boundary");
}

TEST(T9_RepositoryAnalyzer, SupportsExactLanguageAndAnyLanguageFilters) {
    const std::vector<Repository> input{
        make_repository("alice", "cpp", 100, 10, "C++"),
        make_repository("bob", "python", 200, 20, "Python"),
        make_repository("carol", "unknown", 300, 30, "")
    };
    AnalysisOptions options;
    options.language = "C++";

    auto selected = RepositoryAnalyzer{}.analyze(input, options);
    ASSERT_EQ(selected.size(), 1U);
    EXPECT_EQ(selected[0].name, "cpp");

    options.language.clear();
    selected = RepositoryAnalyzer{}.analyze(input, options);
    EXPECT_EQ(selected.size(), 3U);
}

TEST(T10_RepositoryAnalyzer, SortsStarsForksAndUpdateTimeDescending) {
    const std::vector<Repository> input{
        make_repository("org", "alpha", 10, 90, "C++", "2026-01-01T00:00:00Z"),
        make_repository("org", "beta", 30, 20, "C++", "2026-03-01T00:00:00Z"),
        make_repository("org", "gamma", 20, 50, "C++", "2026-02-01T00:00:00Z")
    };
    RepositoryAnalyzer analyzer;
    AnalysisOptions options;

    options.sort_key = "stars";
    auto selected = analyzer.analyze(input, options);
    ASSERT_EQ(selected.size(), 3U);
    EXPECT_EQ(selected[0].name, "beta");
    EXPECT_EQ(selected[1].name, "gamma");
    EXPECT_EQ(selected[2].name, "alpha");

    options.sort_key = "forks";
    selected = analyzer.analyze(input, options);
    EXPECT_EQ(selected[0].name, "alpha");
    EXPECT_EQ(selected[1].name, "gamma");
    EXPECT_EQ(selected[2].name, "beta");

    options.sort_key = "updated";
    selected = analyzer.analyze(input, options);
    EXPECT_EQ(selected[0].name, "beta");
    EXPECT_EQ(selected[1].name, "gamma");
    EXPECT_EQ(selected[2].name, "alpha");
}

TEST(T11_RepositoryAnalyzer, UsesOwnerThenNameForDeterministicTies) {
    const std::vector<Repository> input{
        make_repository("zeta", "first", 100, 10),
        make_repository("alpha", "zulu", 100, 10),
        make_repository("alpha", "able", 100, 10),
        make_repository("beta", "middle", 100, 10)
    };
    AnalysisOptions options;
    options.sort_key = "stars";

    RepositoryAnalyzer analyzer;
    const auto first = analyzer.analyze(input, options);
    const auto second = analyzer.analyze(input, options);

    ASSERT_EQ(first.size(), 4U);
    ASSERT_EQ(second.size(), 4U);
    EXPECT_EQ(first[0].owner + "/" + first[0].name, "alpha/able");
    EXPECT_EQ(first[1].owner + "/" + first[1].name, "alpha/zulu");
    EXPECT_EQ(first[2].owner + "/" + first[2].name, "beta/middle");
    EXPECT_EQ(first[3].owner + "/" + first[3].name, "zeta/first");
    for (std::size_t index = 0; index < first.size(); ++index) {
        EXPECT_EQ(first[index].owner, second[index].owner);
        EXPECT_EQ(first[index].name, second[index].name);
    }
}

TEST(T12_RepositoryAnalyzer, AppliesTopNAfterFilteringAndSorting) {
    const std::vector<Repository> input{
        make_repository("org", "a", 10, 1),
        make_repository("org", "b", 20, 2),
        make_repository("org", "c", 30, 3),
        make_repository("org", "d", 40, 4),
        make_repository("org", "e", 50, 5)
    };
    RepositoryAnalyzer analyzer;
    AnalysisOptions options;

    options.top_n = 3;
    EXPECT_EQ(analyzer.analyze(input, options).size(), 3U);

    options.top_n = 10;
    EXPECT_EQ(analyzer.analyze(input, options).size(), 5U);

    options.top_n = 0;
    EXPECT_TRUE(analyzer.analyze(input, options).empty());
}

TEST(T13_RepositoryAnalyzer, ReturnsEmptySelectionWhenNoRepositoriesMatch) {
    const std::vector<Repository> input{
        make_repository("alice", "alpha", 100, 10, "C++"),
        make_repository("bob", "beta", 200, 20, "Python")
    };
    AnalysisOptions options;
    options.min_stars = 10000;

    EXPECT_TRUE(RepositoryAnalyzer{}.analyze(input, options).empty());
}

TEST(RepositoryAnalyzerValidation, RejectsUnsupportedSortKey) {
    const std::vector<Repository> input{
        make_repository("alice", "alpha", 100, 10)
    };
    AnalysisOptions options;
    options.sort_key = "unknown";

    EXPECT_THROW(RepositoryAnalyzer{}.analyze(input, options), std::invalid_argument);
}
