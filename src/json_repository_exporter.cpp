#include "json_repository_exporter.h"

#include <nlohmann/json.hpp>

#include <fstream>
#include <stdexcept>
#include <vector>

using json = nlohmann::json;

void JsonRepositoryExporter::exportRepositories(
    const std::vector<Repository>& repositories,
    const std::filesystem::path& path) const {
    json output = json::array();

    for (const Repository& repository : repositories) {
        output.push_back({
            {"owner", repository.owner},
            {"name", repository.name},
            {"description", repository.description},
            {"stars", repository.stars},
            {"forks", repository.forks},
            {"language", repository.language},
            {"size", repository.size},
            {"updated_at", repository.updated_at},
            {"url", repository.url}
        });
    }

    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error(
            "Could not open JSON output file: " + path.string());
    }

    file << output.dump(2) << '\n';
    if (!file) {
        throw std::runtime_error(
            "Failed while writing JSON output file: " + path.string());
    }
}
