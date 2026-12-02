#pragma once

#include "repository.h"

#include <cstddef>
#include <vector>

/** @brief Writes human-readable collection and analysis reports to stdout. */
class RepositoryReporter {
public:
    void printCollection(const std::vector<Repository>& repositories) const;

    void printAnalysis(
        std::size_t loaded_count,
        const AnalysisOptions& options,
        const std::vector<Repository>& selected) const;
};
