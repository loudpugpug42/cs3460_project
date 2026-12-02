#include "repository_parser.h"
#include "test_support.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <string>

TEST(T2_RepositoryParser, MapsAllFieldsFromMultipleApiItems) {
    RepositoryParser parser;
    const auto repositories = parser.parse(test_support::valid_api_response());

    ASSERT_EQ(repositories.size(), 2U);

    EXPECT_EQ(repositories[0].owner, "alice");
    EXPECT_EQ(repositories[0].name, "alpha");
    EXPECT_EQ(repositories[0].description, "First test repository");
    EXPECT_EQ(repositories[0].stars, 1500U);
    EXPECT_EQ(repositories[0].forks, 120U);
    EXPECT_EQ(repositories[0].language, "C++");
    EXPECT_EQ(repositories[0].size, 256U);
    EXPECT_EQ(repositories[0].updated_at, "2026-10-01T12:00:00Z");
    EXPECT_EQ(repositories[0].url, "https://github.com/alice/alpha");

    EXPECT_EQ(repositories[1].owner, "bob");
    EXPECT_EQ(repositories[1].name, "beta");
    EXPECT_EQ(repositories[1].stars, 900U);
}

TEST(T3_RepositoryParser, ConvertsNullDescriptionAndLanguageToEmptyStrings) {
    RepositoryParser parser;
    const std::string body = R"json({"items":[{
        "owner":{"login":"nulls"},
        "name":"nullable",
        "description":null,
        "stargazers_count":10,
        "forks_count":2,
        "language":null,
        "size":1,
        "updated_at":"2026-01-01T00:00:00Z",
        "html_url":"https://github.com/nulls/nullable"
    }]})json";

    const auto repositories = parser.parse(body);
    ASSERT_EQ(repositories.size(), 1U);
    EXPECT_TRUE(repositories[0].description.empty());
    EXPECT_TRUE(repositories[0].language.empty());
}

TEST(T4_RepositoryParser, RejectsMalformedAndStructurallyInvalidResponses) {
    RepositoryParser parser;

    EXPECT_THROW(parser.parse("{invalid json"), std::runtime_error);
    EXPECT_THROW(parser.parse(R"({"total_count":0})"), std::runtime_error);
    EXPECT_THROW(parser.parse(R"({"items":[{}]})"), std::runtime_error);
}
