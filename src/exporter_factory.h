#pragma once

#include "repository_exporter.h"

#include <memory>
#include <string>

/** @brief Constructs the exporter matching a requested output format. */
class ExporterFactory {
public:
    static std::unique_ptr<RepositoryExporter> create(
        const std::string& format);
};
