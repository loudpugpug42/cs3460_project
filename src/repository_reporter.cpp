#include "repository_reporter.h"

#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

void RepositoryReporter::printCollection(
    const std::vector<Repository>& repositories) const {
    std::cout << "\n========================================\n"
              << "Repositories collected: " << repositories.size() << '\n'
              << "========================================\n\n";

    for (std::size_t index = 0; index < repositories.size(); ++index) {
        const Repository& repository = repositories[index];
        std::cout << "Repository " << (index + 1) << " of "
                  << repositories.size() << '\n'
                  << "Owner/Name: " << repository.owner << '/'
                  << repository.name << '\n'
                  << "Description: "
                  << (repository.description.empty() ? "(none)" : repository.description)
                  << '\n'
                  << "Stars: " << repository.stars << '\n'
                  << "Forks: " << repository.forks << '\n'
                  << "Language: "
                  << (repository.language.empty() ? "(none)" : repository.language)
                  << '\n'
                  << "Size: " << repository.size << " KB\n"
                  << "Updated: " << repository.updated_at << '\n'
                  << "URL: " << repository.url << '\n'
                  << "----------------------------------------\n";
    }
}

void RepositoryReporter::printAnalysis(
    std::size_t loaded_count,
    const AnalysisOptions& options,
    const std::vector<Repository>& selected) const {
    std::cout << "CS3460 GitHub Crawler - Local Analysis\n"
              << "Repositories loaded: " << loaded_count << '\n'
              << "Filter: stars >= " << options.min_stars << '\n'
              << "Language: "
              << (options.language.empty() ? "any" : options.language) << '\n'
              << "Sort: " << options.sort_key << " (descending)\n"
              << "Top N: " << options.top_n << "\n\n";

    if (selected.empty()) {
        std::cout << "No repositories matched the analysis criteria.\n";
        std::cout << "\nSelected repositories: 0\n";
        return;
    }

    std::cout << std::left << std::setw(45) << "OWNER/NAME"
              << std::right << std::setw(10) << "STARS"
              << std::setw(10) << "FORKS" << "  "
              << std::left << std::setw(18) << "LANGUAGE"
              << "UPDATED\n";
    std::cout << std::string(105, '-') << '\n';

    for (const Repository& repository : selected) {
        const std::string owner_name = repository.owner + "/" + repository.name;
        std::cout << std::left << std::setw(45) << owner_name
                  << std::right << std::setw(10) << repository.stars
                  << std::setw(10) << repository.forks << "  "
                  << std::left << std::setw(18)
                  << (repository.language.empty() ? "(none)" : repository.language)
                  << repository.updated_at << '\n';
    }

    std::cout << "\nSelected repositories: " << selected.size() << '\n';
}
