#!/usr/bin/env bash
# Formats the hand-written C++ (everything but src/generated) with clang-format, as .clang-format says.
#   tools/format.sh           rewrite the files
#   tools/format.sh --check   only say what is not formatted (exit code 1), as the CI does
set -euo pipefail
cd "$(dirname "$0")/.."
mapfile -t files < <(ls src/*/*.cpp src/*/*.hpp tests/*.cpp tests/*.hpp | grep -v '^src/generated/')
if [[ "${1:-}" == --check ]]; then
    clang-format --dry-run --Werror "${files[@]}"
else
    clang-format -i "${files[@]}"
fi
