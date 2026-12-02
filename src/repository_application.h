#pragma once

#include "data_loader.h"
#include "github_client.h"
#include "repository_analyzer.h"
#include "repository_parser.h"
#include "repository_reporter.h"

#include <filesystem>
#include <string>

/**
 * @brief Coordinates collection and local analysis use cases.
 *
 * The application owns its collaborating services and passes repository
 * collections between them. Network, parsing, analysis, reporting, and export
 * details remain in their dedicated classes.
 */
class RepositoryApplication {
private:
    GitHubClient github_client_;
    RepositoryParser parser_;
    DataLoader loader_;
    RepositoryAnalyzer analyzer_;
    RepositoryReporter reporter_;

public:
    explicit RepositoryApplication(
        std::string github_base_url = "https://api.github.com");

    RepositoryApplication(const RepositoryApplication&) = delete;
    RepositoryApplication& operator=(const RepositoryApplication&) = delete;
    ~RepositoryApplication() = default;

    int collect(
        const SearchOptions& options,
        const std::filesystem::path& dataset_path = "repositories.json") const;

    int analyze(
        const AnalysisOptions& options,
        const std::filesystem::path& input_path = "repositories.json",
        const std::string& format = "json",
        const std::filesystem::path& output_path = "selected.json") const;
};
