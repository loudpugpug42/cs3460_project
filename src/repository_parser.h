#pragma once

#include "repository.h"

#include <string>
#include <vector>

/** @brief Converts a GitHub Search API response into repository values. */
class RepositoryParser {
public:
    std::vector<Repository> parse(const std::string& body) const;
};
