#pragma once

#include "repository_exporter.h"

/** @brief Exports repository values as a JSON array. */
class JsonRepositoryExporter final : public RepositoryExporter {
public:
    void exportRepositories(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const override;
};
