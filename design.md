# CS3460 Project - GitHub Crawler

## Final Milestone: Implementation and Evaluation

**Project:** CS3460 GitHub Crawler  
**Document status:** Updated to describe the refactored implementation and its automated test suite. Test execution results must be recorded from the target development environment before final submission.

## Overview

The GitHub Crawler is a C++20 command-line application with two workflows. The collection workflow searches the GitHub REST API, converts the response into shared `Repository` values, reports the returned metadata, and saves a local JSON dataset. The analysis workflow reads that saved dataset without contacting GitHub, filters and sorts the repository values, selects the top N results, reports them, and exports the same selected collection as JSON or CSV.

The final implementation separates network communication, API parsing, local loading, analysis, reporting, and export. `RepositoryApplication` coordinates the workflows. JSON and CSV output are implemented through a common polymorphic exporter interface and selected by `ExporterFactory`.

## 1. Requirements Analysis

The requirements state observable system behavior and are referenced by the tests in Section 3.

| ID | Requirement |
|---|---|
| **R1 - Repository collection** | The system shall accept a configurable GitHub repository search query and request between 1 and 100 public repositories from the GitHub REST Search API. A token may be supplied through `GITHUB_TOKEN`; public searches shall not require a token. |
| **R2 - API response parsing** | The system shall convert returned repository items into the shared `Repository` value type, including owner, name, description, stars, forks, language, size, update time, and HTML URL. Null description and language values shall become empty strings. |
| **R3 - Collection output and persistence** | During collection, the system shall display repository metadata and save collected `Repository` values as a valid JSON array. |
| **R4 - Local dataset loading** | The analysis workflow shall load the local dataset into `std::vector<Repository>` without sending a GitHub request. Missing, malformed, non-array, or structurally invalid datasets shall produce a clear error. |
| **R5 - Repository filtering** | The analyzer shall support a minimum-star filter and an optional exact-match programming-language filter. An empty language option shall permit any language. |
| **R6 - Repository sorting** | The analyzer shall sort filtered values in descending order by stars, forks, or update time. Equal primary values shall be ordered deterministically by owner and then repository name. |
| **R7 - Top-N selection** | The analyzer shall apply top N after filtering and sorting. It shall return N values when at least N match, all matching values when fewer than N match, and an empty result when N is zero. |
| **R8 - Analysis reporting and export** | The system shall report the selected repositories and export exactly the same selected collection to JSON or CSV. Both formats shall contain all nine `Repository` fields. CSV fields containing commas, quotes, or line breaks shall be escaped. |
| **R9 - Command-line configuration and errors** | The command-line interface shall expose collection and analysis options, reject unsupported sort keys or formats, and report invalid arguments and request/file failures. |

## 2. System Design and Implementation

### 2.1 Design approach

The final implementation follows separation of concerns and encapsulation. `main.cpp` parses command-line arguments and delegates work to `RepositoryApplication`; it does not implement HTTP requests, JSON field extraction, sorting, or CSV formatting. The `Repository` type is the single data representation shared by both workflows. `SearchOptions` and `AnalysisOptions` carry configuration values.

The implementation retains the architecture proposed in the Milestone 3 design. The main implementation refinements are that `RepositoryApplication` owns its collaborating service objects directly, the `ExporterFactory` is the construction point for the two export formats, and the GitHub API base URL is constructor-injectable to support local HTTP tests.

### 2.2 Classes and responsibilities

| Class / type | Responsibility and important data | Main interface |
|---|---|---|
| **`Repository`** | Shared value type for one repository: `owner`, `name`, `description`, `stars`, `forks`, `language`, `size`, `updated_at`, and `url`. | Public data members; passed by value or const reference. |
| **`SearchOptions`** | Holds GitHub query text and requested count (default 100). | `query`, `count`. |
| **`AnalysisOptions`** | Holds minimum stars, optional language, sort key, and top-N limit. | `min_stars`, `language`, `sort_key`, `top_n`. |
| **`GitHubClient`** | Makes the HTTPS request, constructs the path and headers, optionally reads `GITHUB_TOKEN`, and checks the response status. Stores an injectable `base_url_` that defaults to GitHub. | Constructor `GitHubClient(std::string base_url)`; `searchRepositories(const SearchOptions&)`. |
| **`RepositoryParser`** | Parses GitHub Search API JSON into `std::vector<Repository>`, including nullable description and language values. | `parse(const std::string&)`. |
| **`DataLoader`** | Reads the saved local JSON array and reconstructs repository values. Does not use `GitHubClient`. | `load(const std::filesystem::path&)`. |
| **`RepositoryAnalyzer`** | Filters by stars/language, sorts with named comparison functions, and applies top N. Does not perform I/O. | `analyze(const std::vector<Repository>&, const AnalysisOptions&)`. |
| **`RepositoryReporter`** | Prints collection details and analysis summaries/tables to standard output. Does not serialize or write files. | `printCollection(...)`, `printAnalysis(...)`. |
| **`RepositoryExporter`** | Abstract interface for exporting a repository collection to a filesystem path. | Virtual `exportRepositories(...)`; virtual destructor. |
| **`JsonRepositoryExporter`** | Serializes the supplied collection as a JSON array with nlohmann/json. | Overrides `exportRepositories(...)`. |
| **`CsvRepositoryExporter`** | Serializes the same repository fields as CSV and escapes commas, quotes, and line breaks. | Overrides `exportRepositories(...)`. |
| **`ExporterFactory`** | Constructs a JSON or CSV exporter based on the requested format. | Static `create(const std::string&)`, returning `std::unique_ptr<RepositoryExporter>`. |
| **`RepositoryApplication`** | Coordinates collection and local analysis. Owns the client, parser, loader, analyzer, and reporter; passes the selected collection unchanged to the exporter. | `collect(...)`, `analyze(...)`. |

### 2.3 Class relationships

`RepositoryApplication` uses composition: its private members are the service objects required to coordinate collection and analysis. The services exchange `Repository` values but do not own each other's state. `JsonRepositoryExporter` and `CsvRepositoryExporter` inherit from `RepositoryExporter` and override its virtual export function. `ExporterFactory` returns the base interface through a smart pointer, so the application can call the same interface regardless of the selected format.

```mermaid
classDiagram
    direction LR
    class Repository {
      +string owner
      +string name
      +string description
      +uint64_t stars
      +uint64_t forks
      +string language
      +uint64_t size
      +string updated_at
      +string url
    }
    class SearchOptions
    class AnalysisOptions
    class RepositoryApplication {
      -GitHubClient github_client_
      -RepositoryParser parser_
      -DataLoader loader_
      -RepositoryAnalyzer analyzer_
      -RepositoryReporter reporter_
      +collect(options, dataset_path) int
      +analyze(options, input, format, output) int
    }
    class GitHubClient {
      -string base_url_
      +searchRepositories(options) optional~string~
    }
    class RepositoryParser {
      +parse(response_body) vector~Repository~
    }
    class DataLoader {
      +load(path) vector~Repository~
    }
    class RepositoryAnalyzer {
      +analyze(input, options) vector~Repository~
    }
    class RepositoryReporter {
      +printCollection(repositories) void
      +printAnalysis(count, options, selected) void
    }
    class RepositoryExporter {
      <<interface>>
      +exportRepositories(repositories, path) void
    }
    class JsonRepositoryExporter
    class CsvRepositoryExporter
    class ExporterFactory {
      +create(format) unique_ptr~RepositoryExporter~
    }
    RepositoryApplication *-- GitHubClient
    RepositoryApplication *-- RepositoryParser
    RepositoryApplication *-- DataLoader
    RepositoryApplication *-- RepositoryAnalyzer
    RepositoryApplication *-- RepositoryReporter
    JsonRepositoryExporter ..|> RepositoryExporter
    CsvRepositoryExporter ..|> RepositoryExporter
    ExporterFactory ..> JsonRepositoryExporter : creates
    ExporterFactory ..> CsvRepositoryExporter : creates
    RepositoryParser ..> Repository : creates
    DataLoader ..> Repository : creates
    RepositoryAnalyzer ..> Repository : filters and orders
    RepositoryReporter ..> Repository : displays
    RepositoryExporter ..> Repository : serializes
```

### 2.4 Representative interfaces

The shared data model and options remain simple value types:

```cpp
struct Repository {
    std::string owner;
    std::string name;
    std::string description;
    std::uint64_t stars{};
    std::uint64_t forks{};
    std::string language;
    std::uint64_t size{};
    std::string updated_at;
    std::string url;
};

struct SearchOptions {
    std::string query{"stars:>0"};
    std::size_t count{100};
};

struct AnalysisOptions {
    std::uint64_t min_stars{};
    std::string language;
    std::string sort_key{"stars"};
    std::size_t top_n{10};
};
```

The exporter abstraction and its concrete implementations are:

```cpp
class RepositoryExporter {
public:
    virtual ~RepositoryExporter() = default;
    virtual void exportRepositories(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const = 0;
};

class JsonRepositoryExporter final : public RepositoryExporter {
public:
    void exportRepositories(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const override;
};

class CsvRepositoryExporter final : public RepositoryExporter {
public:
    void exportRepositories(
        const std::vector<Repository>& repositories,
        const std::filesystem::path& path) const override;
};
```

The factory and application use the interface rather than depending on a concrete format:

```cpp
class ExporterFactory {
public:
    static std::unique_ptr<RepositoryExporter> create(
        const std::string& format);
};

class RepositoryApplication {
private:
    GitHubClient github_client_;
    RepositoryParser parser_;
    DataLoader loader_;
    RepositoryAnalyzer analyzer_;
    RepositoryReporter reporter_;

public:
    explicit RepositoryApplication(
        std::string github_base_url = "https://api.github.com");
    int collect(const SearchOptions& options,
                const std::filesystem::path& dataset_path = "repositories.json") const;
    int analyze(const AnalysisOptions& options,
                const std::filesystem::path& input_path = "repositories.json",
                const std::string& format = "json",
                const std::filesystem::path& output_path = "selected.json") const;
};
```

### 2.5 Class interactions

**Collection (R1-R3).** The CLI creates `SearchOptions` and calls `RepositoryApplication::collect()`. The application asks `GitHubClient` for the response. `RepositoryParser` converts the response into repository values. `RepositoryReporter` prints the collection details, then `ExporterFactory` creates the JSON exporter, which writes the dataset. The API base URL can be changed in tests to use a local HTTP server instead of GitHub.

**Local analysis (R4-R8).** The CLI passes `AnalysisOptions`, the input path, format, and output path to `RepositoryApplication::analyze()`. The application calls `DataLoader`, then `RepositoryAnalyzer`, which performs filter, sort, and top-N in that order. The same selected vector is sent to `RepositoryReporter` and the exporter created by `ExporterFactory`. The exporter does not reload the original dataset or repeat analysis.

```mermaid
sequenceDiagram
    actor User
    participant CLI as main
    participant App as RepositoryApplication
    participant Loader as DataLoader
    participant Analyzer as RepositoryAnalyzer
    participant Reporter as RepositoryReporter
    participant Factory as ExporterFactory
    participant Exporter as JSON or CSV exporter
    User->>CLI: Analysis options
    CLI->>App: analyze(options, paths, format)
    App->>Loader: load(input path)
    Loader-->>App: vector~Repository~
    App->>Analyzer: analyze(repositories, options)
    Analyzer-->>App: selected vector
    App->>Reporter: printAnalysis(..., selected)
    App->>Factory: create(format)
    Factory-->>App: unique_ptr~RepositoryExporter~
    App->>Exporter: exportRepositories(selected, output path)
    App-->>CLI: return status
    CLI-->>User: report and export result
```

### 2.6 C++ language features

| Course feature | Application in this project |
|---|---|
| Classes and encapsulation | Services expose focused public methods and keep internal state, such as `GitHubClient::base_url_`, private. |
| Constructors and destructors | `GitHubClient` and `RepositoryApplication` have explicit constructors; exporter polymorphism is supported by a virtual base destructor. |
| Composition | `RepositoryApplication` owns its client, parser, loader, analyzer, and reporter as private members. |
| Inheritance and runtime polymorphism | JSON and CSV exporters derive from `RepositoryExporter` and override its virtual method. |
| Smart pointers | `ExporterFactory::create()` returns `std::unique_ptr<RepositoryExporter>`, giving the selected concrete exporter automatic lifetime management. |
| Exception handling | Parsing, loading, unsupported factory formats, and file output report failures with exceptions; `main()` catches exceptions and prints an error. |
| STL containers and algorithms | `std::vector<Repository>` stores records; `std::sort` and named comparison functions implement descending sort and deterministic tie-breaking. |

Operator overloading is not needed for the repository's current operations and is therefore not added artificially.

### 2.7 Factory pattern

The Factory pattern is implemented for export-format selection. `ExporterFactory` creates either `JsonRepositoryExporter` or `CsvRepositoryExporter` and returns it as `std::unique_ptr<RepositoryExporter>`. `RepositoryApplication` then invokes `exportRepositories()` without branching on format-specific serialization details. This keeps output-format construction separate from the application workflow and allows another format to be added by implementing the common interface and extending the factory.

## 3. Test Design and Implementation

The automated suite uses GoogleTest for component and integration tests. CTest also launches the actual command-line executable for invalid-argument checks. Temporary directories and known JSON fixtures keep the tests repeatable. A local cpp-httplib server exercises GitHub request handling without relying on the live GitHub service or API rate limits.

### 3.1 Test cases

| ID | Target | Input / setup | Expected result |
|---|---|---|---|
| **T1** | `GitHubClient` / R1 | Use a local HTTP server; request counts 1, 100, 0, and 101. | Counts 1 and 100 reach the server and succeed; 0 and 101 are rejected without a request. |
| **T2** | `RepositoryParser` / R2 | Parse two API items with all metadata fields. | Two repository values are created with the expected fields. |
| **T3** | `RepositoryParser` / R2 | Parse null `description` and `language`. | Both fields become empty strings. |
| **T4** | `RepositoryParser` / R2 | Pass malformed JSON, a response without `items`, and an incomplete item. | Each invalid response raises a clear parsing error. |
| **T5** | Collection application / R3 | Point `GitHubClient` at a local test server; collect two known API items into a temporary file. | Collection reports two records and writes a valid JSON array with both records. |
| **T6** | `DataLoader` / R4 | Load a valid two-object repository JSON array. | Two repository values are returned with matching field values. |
| **T7** | `DataLoader` / R4 | Try a missing file, malformed JSON, top-level object, and object missing required fields. | Each input raises an error; no invalid repository vector is returned. |
| **T8** | `RepositoryAnalyzer` / R5 | Test 999, 1000, and 1001 stars with `min_stars=1000`. | 1000 and 1001 remain; 999 is excluded. |
| **T9** | `RepositoryAnalyzer` / R5 | Test `C++`, `Python`, and empty language values. | Exact `C++` selection returns only C++; empty language permits all. |
| **T10** | `RepositoryAnalyzer` / R6 | Sort known rows by stars, forks, and ISO update time. | Each result is descending by the requested field. |
| **T11** | `RepositoryAnalyzer` / R6 | Use equal primary sort values with different owners and names; repeat. | Ties sort by owner/name, and repeated results have the same order. |
| **T12** | `RepositoryAnalyzer` / R7 | Select top 3, top 10, and top 0 from five matches. | Returns 3, 5, and 0 records respectively. |
| **T13** | Analyzer / reporter / exporters, R5, R7 | Choose filters that match nothing and report/export the empty result. | The selected vector is empty; the reporter explains no matches; JSON is `[]` and CSV contains its header only. |
| **T14** | `RepositoryReporter` / R8 | Capture output for a known selected vector. | Table headings, repository details, and selected count are printed. |
| **T15** | `JsonRepositoryExporter` / R8 | Export a known two-repository selection and parse the output. | JSON array contains exactly the two selected records and all nine fields. |
| **T16** | `CsvRepositoryExporter` / R8 | Export a description and owner containing comma, quote, and newline characters. | CSV quotes and escapes those values; all nine metadata columns are present. |
| **T17** | `ExporterFactory` / R8 | Request `json`, `csv`, and an unsupported format. | Factory returns the appropriate concrete exporter or throws for an unsupported format. |
| **T18** | `RepositoryApplication` / R4-R9 | Analyze a temporary dataset with star/language filters, fork sorting, top 1, and JSON export. Configure an unreachable GitHub URL. | Analysis succeeds without a GitHub request; report and file contain the same selected record. |
| **T19** | CLI / R9 | Run with missing option value, invalid integer, unsupported sort key, and unsupported export format. | Each invalid invocation exits with a nonzero status. |
| **T20** | `GitHubClient` / R1, R3 | Local test server responds with HTTP 403. | Client returns failure and does not treat the response as a successful collection. |

The GoogleTest source contains 22 focused test cases for service behavior (the T13 empty-result checks are split across analyzer, reporter, and exporter tests, with one additional analyzer sort-key validation case). T19 is implemented as four CTest process-level checks against the real executable. Together, CTest discovers 26 test entries.

### 3.2 Requirements coverage

| Requirement | Tests | Evidence |
|---|---|---|
| **R1 - Collection** | T1, T20 | Valid count boundaries, invalid count rejection, and HTTP error handling. |
| **R2 - Parsing** | T2-T4 | Complete field mapping, null handling, and invalid response rejection. |
| **R3 - Persistence** | T5, T20 | Successful collection writes a valid local array; failed requests do not produce a successful collection. |
| **R4 - Loading** | T6, T7, T18 | Valid dataset reconstruction, invalid file errors, and local-only integration. |
| **R5 - Filtering** | T8, T9, T13, T18 | Minimum-star boundary and exact/empty language filter behavior. |
| **R6 - Sorting** | T10, T11, T18 | Three descending sort modes and deterministic tie order. |
| **R7 - Top N** | T12, T13, T18 | Zero, fewer-than-N, and N-result boundaries. |
| **R8 - Report/export** | T5, T13-T18 | Console output, JSON/CSV serialization, CSV escaping, factory selection, and same-selection integration. |
| **R9 - CLI/error behavior** | T1, T17-T20 | Invalid input exits, unknown format rejection, and API failure handling. |

### 3.3 Build and run the tests

The test dependency is declared in `vcpkg.json` as `gtest`. CMake finds GoogleTest when `BUILD_TESTING` is enabled and builds `github_crawler_tests`. CTest discovers 22 GoogleTest cases and also runs four command-line failure checks, for 26 test entries in total.

From the repository root, with CMake, Ninja, Clang++, and vcpkg installed and `VCPKG_ROOT` set:

```bash
./run_tests.sh
```

The script builds the application and test executable, then runs:

```bash
ctest --test-dir build --output-on-failure
```

To run tests after an existing build without rebuilding:

```bash
ctest --test-dir build --output-on-failure
```

## 4. Evaluation Results

**Execution status at document preparation:** The test suite has been implemented, but its execution has not yet been verified in the user's Windows or Linux development environment. The document does not mark unexecuted tests as passing. The current artifact-preparation environment does not have the project's vcpkg-installed `cpp-httplib`, `nlohmann_json`, or GoogleTest packages available, so a complete build and CTest run could not be performed here.

Run `./run_tests.sh` in the project environment and replace the pending entries below with the actual CTest results before submission.

| Test group | Expected result | Actual result | Status |
|---|---|---|---|
| T1-T4: GitHub client and parser | Request validation and parser mapping/error tests pass. | Pending local execution. | Not run |
| T5-T7: Collection persistence and data loading | Collection fixture persists correctly; valid and invalid datasets are handled. | Pending local execution. | Not run |
| T8-T13: Repository analysis | Filters, sort orders, ties, top-N, and empty selections behave as specified. | Pending local execution. | Not run |
| T14-T17: Reporting and exporters | Reporter output, JSON/CSV contents, CSV escaping, and factory behavior are correct. | Pending local execution. | Not run |
| T18: End-to-end local analysis | The application reports and exports the same selected rows without a GitHub request. | Pending local execution. | Not run |
| T19: Command-line validation | Four invalid CLI invocations exit unsuccessfully. | Pending local execution. | Not run |
| T20: GitHub HTTP failure | A non-200 local test response is reported as a request failure. | Pending local execution. | Not run |

### Remaining limitations

- The collection workflow still depends on network access to GitHub when the `collect` command is used. The analysis workflow is local-only and is tested with temporary datasets.
- GitHub Search API result availability and rate limits are controlled by GitHub; the test suite uses a local HTTP server and therefore does not measure live API availability.
- The API version header and GitHub response schema may change in the future. The parser currently expects the fields documented in this project’s repository model.
- Actual pass/fail results must be copied from the Windows and/or Linux CTest run. No test should be reported as passing until it has been executed.

## Conclusion

The final implementation uses the object-oriented design proposed in Milestone 3: `RepositoryApplication` coordinates focused services, and the Factory pattern selects a polymorphic JSON or CSV exporter. Encapsulation, constructors/destructors, composition, inheritance, virtual functions, smart pointers, exceptions, and STL algorithms are used where they support the application's responsibilities. The automated suite is organized under `tests/` and covers the collection, parsing, loading, analysis, reporting, exporting, and CLI workflows. The remaining finalization step is to execute the suite in the project's configured development environment and record the observed results above.
