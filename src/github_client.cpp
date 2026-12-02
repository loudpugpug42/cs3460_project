#include "github_client.h"

#include <httplib.h>

#include <cstdlib>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#ifdef _WIN32
#include <stdlib.h>
#endif

namespace {

std::optional<std::string> get_environment_variable(const char* name) {
#ifdef _WIN32
    char* raw_value = nullptr;
    std::size_t length = 0;

    if (_dupenv_s(&raw_value, &length, name) != 0 || raw_value == nullptr) {
        std::free(raw_value);
        return std::nullopt;
    }

    std::string value(raw_value);
    std::free(raw_value);
#else
    const char* raw_value = std::getenv(name);
    if (raw_value == nullptr) {
        return std::nullopt;
    }

    std::string value(raw_value);
#endif

    if (value.empty()) {
        return std::nullopt;
    }

    return value;
}

} // namespace

GitHubClient::GitHubClient(std::string base_url)
    : base_url_(std::move(base_url)) {
    if (base_url_.empty()) {
        throw std::invalid_argument("GitHub API base URL cannot be empty.");
    }
}

std::optional<std::string> GitHubClient::searchRepositories(
    const SearchOptions& options) const {

    if (options.count == 0 || options.count > 100) {
        std::cerr << "Error: repository count must be between 1 and 100.\n";
        return std::nullopt;
    }

    if (options.query.empty()) {
        std::cerr << "Error: repository search query cannot be empty.\n";
        return std::nullopt;
    }

    httplib::Client client(base_url_);
    const std::string path =
        "/search/repositories?q=" +
        httplib::encode_uri_component(options.query) +
        "&per_page=" + std::to_string(options.count);

    httplib::Headers headers{
        {"Accept", "application/vnd.github+json"},
        {"X-GitHub-Api-Version", "2026-03-10"},
        {"User-Agent", "cs3460-github-crawler"}
    };

    if (const auto token = get_environment_variable("GITHUB_TOKEN")) {
        headers.emplace("Authorization", "Bearer " + *token);
    }

    const auto result = client.Get(path, headers);
    if (!result) {
        std::cerr << "GitHub request failed: "
                  << httplib::to_string(result.error()) << '\n';
        return std::nullopt;
    }

    if (result->status != 200) {
        std::cerr << "GitHub API returned HTTP " << result->status << '\n';
        if (!result->body.empty()) {
            std::cerr << "API response: " << result->body << '\n';
        }
        return std::nullopt;
    }

    return result->body;
}
