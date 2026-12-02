#include "repository_application.h"

#include <cstdint>
#include <exception>
#include <filesystem>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>

namespace {

void print_help(const char* executable) {
    std::cout
        << "CS3460 GitHub Crawler\n\n"
        << "Milestone 2 analysis:\n"
        << "  " << executable << " [options]\n\n"
        << "Options:\n"
        << "  --input FILE       Dataset path (default: repositories.json)\n"
        << "  --min-stars N      Minimum star count (default: 0)\n"
        << "  --language LANG    Exact language filter (default: any)\n"
        << "  --sort KEY         stars, forks, or updated (default: stars)\n"
        << "  --top N            Maximum rows to select (default: 10)\n"
        << "  --format FORMAT    json or csv (default: json)\n"
        << "  --output FILE      Output path (default: selected.json/csv)\n"
        << "  --help             Show this help message\n\n"
        << "Milestone 1 collection:\n"
        << "  " << executable << " collect [SEARCH_CRITERION...]\n\n"
        << "Examples:\n"
        << "  " << executable << " --min-stars 1000 --sort stars --top 5\n"
        << "  " << executable << " --language C++ --sort forks --top 10 --format csv\n"
        << "  " << executable << " collect \"stars:>1000\"\n";
}

std::string require_value(int& index, int argc, char* argv[],
                          const std::string& option) {
    if (index + 1 >= argc) {
        throw std::invalid_argument("Missing value after " + option);
    }
    ++index;
    return argv[index];
}

std::uint64_t parse_uint64(const std::string& text,
                           const std::string& option) {
    if (text.empty() || text.front() == '-') {
        throw std::invalid_argument(
            "Invalid non-negative integer for " + option + ": " + text);
    }

    std::size_t parsed_characters = 0;
    const unsigned long long value = std::stoull(text, &parsed_characters);
    if (parsed_characters != text.size()) {
        throw std::invalid_argument("Invalid integer for " + option + ": " + text);
    }
    if (value > std::numeric_limits<std::uint64_t>::max()) {
        throw std::invalid_argument("Integer is too large for " + option);
    }
    return static_cast<std::uint64_t>(value);
}

std::size_t parse_size(const std::string& text, const std::string& option) {
    const std::uint64_t value = parse_uint64(text, option);
    if (value > std::numeric_limits<std::size_t>::max()) {
        throw std::invalid_argument("Value is too large for " + option);
    }
    return static_cast<std::size_t>(value);
}

int run_collection(RepositoryApplication& application,
                   int argc, char* argv[]) {
    SearchOptions options;
    options.query = "stars:>0";
    options.count = 100;

    if (argc > 2) {
        options.query.clear();
        for (int index = 2; index < argc; ++index) {
            if (!options.query.empty()) {
                options.query += ' ';
            }
            options.query += argv[index];
        }
    }

    std::cout << "Milestone 1: GitHub collection\n"
              << "Search criterion: " << options.query << '\n'
              << "Requested repositories: " << options.count << "\n\n";
    return application.collect(options);
}

int run_analysis(RepositoryApplication& application,
                 int argc, char* argv[]) {
    AnalysisOptions options;
    std::filesystem::path input_path = "repositories.json";
    std::filesystem::path output_path;
    std::string format = "json";

    for (int index = 1; index < argc; ++index) {
        const std::string argument = argv[index];

        if (argument == "--help") {
            print_help(argv[0]);
            return 0;
        }
        if (argument == "--input") {
            input_path = require_value(index, argc, argv, argument);
        }
        else if (argument == "--min-stars") {
            options.min_stars = parse_uint64(
                require_value(index, argc, argv, argument), argument);
        }
        else if (argument == "--language") {
            options.language = require_value(index, argc, argv, argument);
        }
        else if (argument == "--sort") {
            options.sort_key = require_value(index, argc, argv, argument);
        }
        else if (argument == "--top") {
            options.top_n = parse_size(
                require_value(index, argc, argv, argument), argument);
        }
        else if (argument == "--format") {
            format = require_value(index, argc, argv, argument);
        }
        else if (argument == "--output") {
            output_path = require_value(index, argc, argv, argument);
        }
        else {
            throw std::invalid_argument(
                "Unknown option: " + argument +
                ". Use --help to see available options.");
        }
    }

    if (format != "json" && format != "csv") {
        throw std::invalid_argument("Invalid output format. Use json or csv.");
    }

    if (output_path.empty()) {
        output_path = (format == "json") ? "selected.json" : "selected.csv";
    }

    return application.analyze(options, input_path, format, output_path);
}

} // namespace

int main(int argc, char* argv[]) {
    try {
        RepositoryApplication application;
        if (argc > 1 && std::string(argv[1]) == "collect") {
            return run_collection(application, argc, argv);
        }
        return run_analysis(application, argc, argv);
    }
    catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
}
