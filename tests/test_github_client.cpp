#include "github_client.h"
#include "test_support.h"

#include <gtest/gtest.h>

#include <atomic>
#include <mutex>
#include <string>
#include <vector>

using test_support::LocalHttpServer;

TEST(T1_GitHubClient, AcceptsCountBoundariesAndRejectsOutOfRangeCounts) {
    std::atomic<int> request_count{0};
    std::mutex values_mutex;
    std::vector<std::string> received_counts;

    LocalHttpServer server([&](httplib::Server& http) {
        http.Get("/search/repositories",
            [&](const httplib::Request& request, httplib::Response& response) {
                ++request_count;
                {
                    std::lock_guard<std::mutex> lock(values_mutex);
                    received_counts.push_back(request.get_param_value("per_page"));
                }
                response.set_content(R"({"items":[]})", "application/json");
            });
    });

    GitHubClient client(server.base_url());
    SearchOptions options;
    options.query = "stars:>0";

    options.count = 1;
    EXPECT_TRUE(client.searchRepositories(options).has_value());

    options.count = 100;
    EXPECT_TRUE(client.searchRepositories(options).has_value());

    options.count = 0;
    EXPECT_FALSE(client.searchRepositories(options).has_value());

    options.count = 101;
    EXPECT_FALSE(client.searchRepositories(options).has_value());

    EXPECT_EQ(request_count.load(), 2);
    {
        std::lock_guard<std::mutex> lock(values_mutex);
        ASSERT_EQ(received_counts.size(), 2U);
        EXPECT_EQ(received_counts[0], "1");
        EXPECT_EQ(received_counts[1], "100");
    }
}

TEST(T20_GitHubClient, ReportsNonSuccessfulHttpResponse) {
    LocalHttpServer server([](httplib::Server& http) {
        http.Get("/search/repositories",
            [](const httplib::Request&, httplib::Response& response) {
                response.status = 403;
                response.set_content("rate limit exceeded", "text/plain");
            });
    });

    GitHubClient client(server.base_url());
    SearchOptions options;
    options.query = "stars:>0";
    options.count = 1;

    EXPECT_FALSE(client.searchRepositories(options).has_value());
}
