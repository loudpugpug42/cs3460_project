# Testing the GitHub Crawler

The project uses GoogleTest for component and integration tests and CTest for command-line process checks. The tests use temporary files and a local cpp-httplib HTTP server; they do not depend on live GitHub API access.

## Prerequisites

Install the tools documented in `README.md`: Clang++, CMake, Ninja, Git, and vcpkg. Set `VCPKG_ROOT` to the vcpkg installation directory. The `vcpkg.json` manifest includes the test-only `gtest` dependency, in addition to `cpp-httplib` with OpenSSL support and `nlohmann-json`.

## Build and run all tests

From the repository root:

```bash
./run_tests.sh
```

The script configures the CMake project with `BUILD_TESTING=ON`, builds the application and test executable, then runs CTest with failure output enabled.

To run tests again without rebuilding:

```bash
ctest --test-dir build --output-on-failure
```

To list discovered tests:

```bash
ctest --test-dir build -N
```

## Test organization

- `tests/test_github_client.cpp`: request count validation and non-success HTTP responses.
- `tests/test_repository_parser.cpp`: API field mapping, nullable fields, and malformed responses.
- `tests/test_data_loader.cpp`: valid and invalid local datasets.
- `tests/test_repository_analyzer.cpp`: filters, sorting, deterministic tie-breaking, top-N, and invalid sort keys.
- `tests/test_exporters.cpp`: JSON output, CSV escaping, empty exports, and factory selection.
- `tests/test_reporter.cpp`: analysis table and no-match reporting.
- `tests/test_application.cpp`: collection persistence and end-to-end local analysis.
- CTest entries named `T19_CLI_*`: invalid command-line argument handling by the actual executable.
- `tests/fixtures/cli_repositories.json`: controlled input for CLI validation.

The local HTTP tests bind to an available loopback port and configure `GitHubClient` with that local base URL. They therefore test request behavior without sending requests to GitHub. The suite currently defines 22 GoogleTest cases plus four CTest command-line checks (26 discovered test entries in total).

## Verified platforms and results

The application was built and ran the full CTest suite successfully on:

- **Windows:** 26 of 26 CTest entries passed (100%); CTest reported 0.56 seconds total test time.
- **Fedora Linux:** 26 of 26 CTest entries passed (100%); CTest reported 0.09 seconds total test time.

macOS has not yet been independently tested.

The CSV tests normalize CRLF and LF line endings before comparing file contents. This keeps the assertions focused on CSV field values and escaping rather than platform-specific text-mode newline translation.
