#!/usr/bin/env bash
# Portable C++20 qualification. Keep executables outside repository source.
set -euo pipefail
if [[ $# -ne 1 || "$1" != /* ]]; then
    echo "Usage: $0 /absolute/scratch-output-directory" >&2
    exit 2
fi
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
out="$(realpath -m "$1")"
if [[ "$out" == "$root" || "$out" == "$root/"* ]]; then
    echo "Output directory must be outside repository" >&2
    exit 2
fi
mkdir -p "$out"
flags=(-std=c++20 -Wall -Wextra -Werror -O2)
if [[ "${QUARTERMASTER_UBSAN:-0}" == 1 ]]; then
    flags+=(-fsanitize=undefined -fno-sanitize-recover=undefined)
fi
cd "$root"
for case in Tests/Quartermaster/*.cpp Tests/Equipment/ReelKit.cpp Tests/Equipment/GrappleTransfer.cpp; do
    name="$(basename "$case" .cpp)"
    "${CXX:-g++}" "${flags[@]}" -I Source/UnwrittenLands/Equipment "$case" -o "$out/$name"
    "$out/$name"
done
