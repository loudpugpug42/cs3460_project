#pragma once

#include "repository_exporter.h"

/** @brief Exports repository values as a standards-compliant CSV file. */
class CsvRepositoryExporter final : public RepositoryExporter {
public:
    void exportRepositories(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const override;
};
