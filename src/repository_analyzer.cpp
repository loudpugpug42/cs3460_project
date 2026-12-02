#include "repository_analyzer.h"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

bool matches_filters(const Repository& repository,
                     const AnalysisOptions& options) {
    if (repository.stars < options.min_stars) {
        return false;
    }
    if (!options.language.empty() && repository.language != options.language) {
        return false;
    }
    return true;
}

bool compare_owner_name(const Repository& left, const Repository& right) {
    if (left.owner != right.owner) {
        return left.owner < right.owner;
    }
    return left.name < right.name;
}

bool compare_by_stars(const Repository& left, const Repository& right) {
    if (left.stars != right.stars) {
        return left.stars > right.stars;
    }
    return compare_owner_name(left, right);
}

bool compare_by_forks(const Repository& left, const Repository& right) {
    if (left.forks != right.forks) {
        return left.forks > right.forks;
    }
    return compare_owner_name(left, right);
}

bool compare_by_updated(const Repository& left, const Repository& right) {
    if (left.updated_at != right.updated_at) {
        return left.updated_at > right.updated_at;
    }
    return compare_owner_name(left, right);
}

} // namespace

std::vector<Repository> RepositoryAnalyzer::analyze(
    const std::vector<Repository>& input,
    const AnalysisOptions& options) const {
    if (options.sort_key != "stars" && options.sort_key != "forks" &&
        options.sort_key != "updated") {
        throw std::invalid_argument(
            "Invalid sort key. Use stars, forks, or updated.");
    }

    std::vector<Repository> selected;
    selected.reserve(input.size());

    for (const Repository& repository : input) {
        if (matches_filters(repository, options)) {
            selected.push_back(repository);
        }
    }

    if (options.sort_key == "stars") {
        std::sort(selected.begin(), selected.end(), compare_by_stars);
    }
    else if (options.sort_key == "forks") {
        std::sort(selected.begin(), selected.end(), compare_by_forks);
    }
    else {
        std::sort(selected.begin(), selected.end(), compare_by_updated);
    }

    if (selected.size() > options.top_n) {
        selected.resize(options.top_n);
    }

    return selected;
}
