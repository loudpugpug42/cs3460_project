#!/usr/bin/env bash

set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# Configure and build the application and GoogleTest target.
./build.sh

# Run the unit, integration, and command-line tests.
ctest --test-dir build --output-on-failure
