#include "data_loader.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using json = nlohmann::json;

std::vector<Repository> DataLoader::load(
    const std::filesystem::path& path) const {
    std::ifstream input(path);
    if (!input) {
        throw std::runtime_error(
            "Cannot open repository dataset: " + path.string());
    }

    json root;
    try {
        input >> root;
    }
    catch (const json::exception& error) {
        throw std::runtime_error(
            std::string("Invalid repository dataset JSON: ") + error.what());
    }

    if (!root.is_array()) {
        throw std::runtime_error(
            "Repository dataset must be a JSON array.");
    }

    std::vector<Repository> repositories;
    repositories.reserve(root.size());

    try {
        for (const auto& item : root) {
            if (!item.is_object()) {
                throw std::runtime_error(
                    "Each repository dataset entry must be a JSON object.");
            }

            Repository repository;
            repository.owner = item.at("owner").get<std::string>();
            repository.name = item.at("name").get<std::string>();
            repository.description = item.at("description").is_null()
                ? ""
                : item.at("description").get<std::string>();
            repository.stars = item.at("stars").get<std::uint64_t>();
            repository.forks = item.at("forks").get<std::uint64_t>();
            repository.language = item.at("language").is_null()
                ? ""
                : item.at("language").get<std::string>();
            repository.size = item.at("size").get<std::uint64_t>();
            repository.updated_at = item.at("updated_at").get<std::string>();
            repository.url = item.at("url").get<std::string>();
            repositories.push_back(std::move(repository));
        }
    }
    catch (const json::exception& error) {
        throw std::runtime_error(
            std::string("Invalid repository record in dataset: ") + error.what());
    }

    return repositories;
}
