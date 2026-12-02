#include "data_loader.h"
#include "test_support.h"

#include <gtest/gtest.h>

#include <filesystem>
#include <stdexcept>
#include <vector>

using test_support::TemporaryDirectory;
using test_support::make_repository;

TEST(T6_DataLoader, LoadsValidRepositoryArray) {
    TemporaryDirectory temporary;
    const auto path = temporary.path() / "repositories.json";
    const std::vector<Repository> expected{
        make_repository("alice", "alpha", 1500, 120, "C++"),
        make_repository("bob", "beta", 900, 80, "Python")
    };
    test_support::write_dataset(path, expected);

    DataLoader loader;
    const auto loaded = loader.load(path);

    ASSERT_EQ(loaded.size(), 2U);
    EXPECT_EQ(loaded[0].owner, expected[0].owner);
    EXPECT_EQ(loaded[0].name, expected[0].name);
    EXPECT_EQ(loaded[0].description, expected[0].description);
    EXPECT_EQ(loaded[0].stars, expected[0].stars);
    EXPECT_EQ(loaded[0].forks, expected[0].forks);
    EXPECT_EQ(loaded[0].language, expected[0].language);
    EXPECT_EQ(loaded[0].size, expected[0].size);
    EXPECT_EQ(loaded[0].updated_at, expected[0].updated_at);
    EXPECT_EQ(loaded[0].url, expected[0].url);
}

TEST(T7_DataLoader, RejectsMissingMalformedNonArrayAndInvalidRecords) {
    TemporaryDirectory temporary;
    DataLoader loader;

    EXPECT_THROW(loader.load(temporary.path() / "missing.json"), std::runtime_error);

    const auto malformed = temporary.path() / "malformed.json";
    test_support::write_text(malformed, "{not json");
    EXPECT_THROW(loader.load(malformed), std::runtime_error);

    const auto non_array = temporary.path() / "object.json";
    test_support::write_text(non_array, R"({"items":[]})");
    EXPECT_THROW(loader.load(non_array), std::runtime_error);

    const auto invalid_record = temporary.path() / "missing_field.json";
    test_support::write_text(invalid_record, R"([{"owner":"alice"}])");
    EXPECT_THROW(loader.load(invalid_record), std::runtime_error);
}
