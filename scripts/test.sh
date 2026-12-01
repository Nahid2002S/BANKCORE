#!/usr/bin/env bash
set -euo pipefail
mkdir -p build
mapfile -t sources < <(find src -maxdepth 1 -name '*.cpp' ! -name 'main.cpp' -print | sort)
all_sources=(src/*.cpp)
g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude "${all_sources[@]}" -lsodium -o build/BankCore

g++ -std=c++17 -Wall -Wextra -pedantic -Iinclude tests/integration_test.cpp "${sources[@]}" -lsodium -o build/bankcore_integration_test
TEST_DIR="$(mktemp -d)"
trap 'rm -rf "$TEST_DIR"' EXIT
(
  cd "$TEST_DIR"
  "$OLDPWD/build/bankcore_integration_test"
)
