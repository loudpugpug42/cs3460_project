#pragma once

#include "repository.h"

#include <optional>
#include <string>

/**
 * @brief Sends repository search requests to the GitHub REST API.
 *
 * The base URL is configurable so request behavior can be exercised against
 * a local HTTP test server without changing production code.
 */
class GitHubClient {
private:
    std::string base_url_;

public:
    explicit GitHubClient(
        std::string base_url = "https://api.github.com");

    GitHubClient(const GitHubClient&) = default;
    GitHubClient& operator=(const GitHubClient&) = default;
    ~GitHubClient() = default;

    std::optional<std::string> searchRepositories(
        const SearchOptions& options) const;
};
