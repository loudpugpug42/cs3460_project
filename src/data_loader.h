#pragma once

#include "repository.h"

#include <filesystem>
#include <vector>

/** @brief Loads the local M1 repository dataset from a JSON file. */
class DataLoader {
public:
    std::vector<Repository> load(
        const std::filesystem::path& path) const;
};
