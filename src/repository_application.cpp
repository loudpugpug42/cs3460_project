#include "repository_application.h"

#include "exporter_factory.h"

#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>

RepositoryApplication::RepositoryApplication(std::string github_base_url)
    : github_client_(std::move(github_base_url)) {}

int RepositoryApplication::collect(
    const SearchOptions& options,
    const std::filesystem::path& dataset_path) const {
    const std::optional<std::string> response =
        github_client_.searchRepositories(options);

    if (!response) {
        return 1;
    }

    const std::vector<Repository> repositories = parser_.parse(*response);
    reporter_.printCollection(repositories);

    const auto exporter = ExporterFactory::create("json");
    exporter->exportRepositories(repositories, dataset_path);

    std::cout << "\nCollection complete.\n"
              << "Repositories collected: " << repositories.size() << '\n'
              << "Dataset saved to: " << dataset_path.string() << '\n';
    return 0;
}

int RepositoryApplication::analyze(
    const AnalysisOptions& options,
    const std::filesystem::path& input_path,
    const std::string& format,
    const std::filesystem::path& output_path) const {
    const std::vector<Repository> repositories = loader_.load(input_path);
    const std::vector<Repository> selected =
        analyzer_.analyze(repositories, options);

    std::cout << "Dataset: " << input_path.string() << '\n';
    reporter_.printAnalysis(repositories.size(), options, selected);

    const auto exporter = ExporterFactory::create(format);
    exporter->exportRepositories(selected, output_path);

    std::cout << "Export format: " << format << '\n'
              << "Exported to: " << output_path.string() << '\n';
    return 0;
}
