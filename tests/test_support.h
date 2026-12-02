#pragma once

#include "repository.h"

#include <httplib.h>
#include <nlohmann/json.hpp>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <utility>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

namespace test_support {

using json = nlohmann::json;

inline Repository make_repository(
    std::string owner,
    std::string name,
    std::uint64_t stars,
    std::uint64_t forks,
    std::string language = "C++",
    std::string updated_at = "2026-01-01T00:00:00Z",
    std::string description = "A test repository") {
    Repository repository;
    repository.owner = std::move(owner);
    repository.name = std::move(name);
    repository.description = std::move(description);
    repository.stars = stars;
    repository.forks = forks;
    repository.language = std::move(language);
    repository.size = 123;
    repository.updated_at = std::move(updated_at);
    repository.url = "https://github.com/" + repository.owner + "/" + repository.name;
    return repository;
}

inline json to_json_value(const Repository& repository) {
    return {
        {"owner", repository.owner},
        {"name", repository.name},
        {"description", repository.description},
        {"stars", repository.stars},
        {"forks", repository.forks},
        {"language", repository.language},
        {"size", repository.size},
        {"updated_at", repository.updated_at},
        {"url", repository.url}
    };
}

inline void write_text(
    const std::filesystem::path& path,
    const std::string& contents) {
    std::ofstream output(path, std::ios::binary);
    if (!output) {
        throw std::runtime_error("Could not create test file: " + path.string());
    }
    output << contents;
    if (!output) {
        throw std::runtime_error("Could not write test file: " + path.string());
    }
}

inline void write_dataset(
    const std::filesystem::path& path,
    const std::vector<Repository>& repositories) {
    json root = json::array();
    for (const auto& repository : repositories) {
        root.push_back(to_json_value(repository));
    }
    write_text(path, root.dump(2) + "\n");
}

class TemporaryDirectory {
private:
    std::filesystem::path path_;

public:
    TemporaryDirectory() {
        static std::atomic<unsigned long long> counter{0};
        const auto stamp = std::chrono::steady_clock::now()
                               .time_since_epoch()
                               .count();
        path_ = std::filesystem::temp_directory_path() /
                ("cs3460_test_" + std::to_string(stamp) + "_" +
                 std::to_string(counter.fetch_add(1)));
        std::filesystem::create_directories(path_);
    }

    TemporaryDirectory(const TemporaryDirectory&) = delete;
    TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

    ~TemporaryDirectory() {
        std::error_code error;
        std::filesystem::remove_all(path_, error);
    }

    const std::filesystem::path& path() const noexcept {
        return path_;
    }
};

class CoutCapture {
private:
    std::ostringstream stream_;
    std::streambuf* previous_;

public:
    CoutCapture() : previous_(std::cout.rdbuf(stream_.rdbuf())) {}
    CoutCapture(const CoutCapture&) = delete;
    CoutCapture& operator=(const CoutCapture&) = delete;

    ~CoutCapture() {
        std::cout.rdbuf(previous_);
    }

    std::string str() const {
        return stream_.str();
    }
};

class LocalHttpServer {
private:
    httplib::Server server_;
    int port_{-1};
    std::thread thread_;

public:
    explicit LocalHttpServer(
        const std::function<void(httplib::Server&)>& configure) {
        configure(server_);
        port_ = server_.bind_to_any_port("127.0.0.1");
        if (port_ <= 0) {
            throw std::runtime_error("Could not bind local test HTTP server.");
        }
        thread_ = std::thread([this]() {
            server_.listen_after_bind();
        });
        server_.wait_until_ready();
    }

    LocalHttpServer(const LocalHttpServer&) = delete;
    LocalHttpServer& operator=(const LocalHttpServer&) = delete;

    ~LocalHttpServer() {
        server_.stop();
        if (thread_.joinable()) {
            thread_.join();
        }
    }

    std::string base_url() const {
        return "http://127.0.0.1:" + std::to_string(port_);
    }
};

inline std::string valid_api_response() {
    return R"json({
        "total_count": 2,
        "items": [
            {
                "owner": {"login": "alice"},
                "name": "alpha",
                "description": "First test repository",
                "stargazers_count": 1500,
                "forks_count": 120,
                "language": "C++",
                "size": 256,
                "updated_at": "2026-10-01T12:00:00Z",
                "html_url": "https://github.com/alice/alpha"
            },
            {
                "owner": {"login": "bob"},
                "name": "beta",
                "description": "Second test repository",
                "stargazers_count": 900,
                "forks_count": 80,
                "language": "Python",
                "size": 512,
                "updated_at": "2026-09-20T08:30:00Z",
                "html_url": "https://github.com/bob/beta"
            }
        ]
    })json";
}

inline std::string normalize_line_endings(
    const std::string& input) {

    std::string normalized;
    normalized.reserve(input.size());

    for (std::size_t i = 0; i < input.size(); ++i) {
        if (input[i] == '\r' &&
            i + 1 < input.size() &&
            input[i + 1] == '\n') {

            normalized += '\n';
            ++i;
        }
        else {
            normalized += input[i];
        }
    }

    return normalized;
}

} // namespace test_support
