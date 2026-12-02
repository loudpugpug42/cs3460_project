#include "exporter_factory.h"

#include "csv_repository_exporter.h"
#include "json_repository_exporter.h"

#include <memory>
#include <stdexcept>
#include <string>

std::unique_ptr<RepositoryExporter> ExporterFactory::create(
    const std::string& format) {
    if (format == "json") {
        return std::make_unique<JsonRepositoryExporter>();
    }
    if (format == "csv") {
        return std::make_unique<CsvRepositoryExporter>();
    }

    throw std::invalid_argument(
        "Unsupported export format '" + format + "'. Use json or csv.");
}
