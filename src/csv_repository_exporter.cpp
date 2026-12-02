#include "csv_repository_exporter.h"

#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

std::string escape_csv(const std::string& value) {
    if (value.find_first_of(",\"\r\n") == std::string::npos) {
        return value;
    }

    std::string escaped = "\"";
    for (const char character : value) {
        if (character == '"') {
            escaped += "\"\"";
        }
        else {
            escaped += character;
        }
    }
    escaped += '"';
    return escaped;
}

void write_csv_row(std::ofstream& file,
                   const std::vector<std::string>& fields) {
    for (std::size_t index = 0; index < fields.size(); ++index) {
        if (index != 0) {
            file << ',';
        }
        file << escape_csv(fields[index]);
    }
    file << '\n';
}

} // namespace

void CsvRepositoryExporter::exportRepositories(
    const std::vector<Repository>& repositories,
    const std::filesystem::path& path) const {
    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error(
            "Could not open CSV output file: " + path.string());
    }

    write_csv_row(file, {
        "owner", "name", "description", "stars", "forks",
        "language", "size", "updated_at", "url"
    });

    for (const Repository& repository : repositories) {
        write_csv_row(file, {
            repository.owner,
            repository.name,
            repository.description,
            std::to_string(repository.stars),
            std::to_string(repository.forks),
            repository.language,
            std::to_string(repository.size),
            repository.updated_at,
            repository.url
        });
    }

    if (!file) {
        throw std::runtime_error(
            "Failed while writing CSV output file: " + path.string());
    }
}
