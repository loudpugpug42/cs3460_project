#pragma once

#include "repository.h"

#include <filesystem>
#include <vector>

/**
 * @brief Common interface for exporting a selected repository collection.
 *
 * Concrete exporters implement a serialization format while callers depend
 * only on this interface.
 */
class RepositoryExporter {
public:
    virtual ~RepositoryExporter() = default;

    virtual void exportRepositories(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const = 0;
};
