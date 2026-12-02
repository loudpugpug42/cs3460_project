#pragma once

#include "repository.h"

#include <vector>

/** @brief Filters, sorts, and selects repositories without performing I/O. */
class RepositoryAnalyzer {
public:
    std::vector<Repository> analyze(
        const std::vector<Repository>& input,
        const AnalysisOptions& options) const;
};
