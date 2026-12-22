#!/usr/bin/env bash
set -euo pipefail
if [[ $# -ne 1 || "$1" != /* ]]; then echo "Usage: $0 /absolute/scratch-output-directory" >&2; exit 2; fi
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
out="$(realpath -m "$1")"
if [[ "$out" == "$root" || "$out" == "$root/"* ]]; then echo "Output must be outside source" >&2; exit 2; fi
mkdir -p "$out"
flags=(-std=c++20 -O2 -Wall -Wextra -Werror)
if [[ "${UBSAN:-0}" == 1 ]]; then flags+=(-fsanitize=undefined -fno-sanitize-recover=undefined); fi
cd "$root"
folder="$(basename "$(dirname "${BASH_SOURCE[0]}")")"
for case in "Tests/$folder/"*.cpp; do
 name="$(basename "$case" .cpp)"
 "${CXX:-g++}" "${flags[@]}" "$case" -o "$out/$name"
 "$out/$name"
done
