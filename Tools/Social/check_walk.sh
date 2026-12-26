#!/bin/sh
set -eu
cd "$(dirname "$0")"
dir="$(mktemp -d)"
trap 'rm -f "$dir/route-spec"; rmdir "$dir"' EXIT
# Keep assertions on in both modes.
if [ "${1:-}" = "--sanitize" ]; then
    set -- -O1 -fno-omit-frame-pointer -fsanitize=address,undefined -fno-sanitize-recover=all
else
    set -- -O2
fi
c++ -std=c++20 -Wall -Wextra -Wpedantic -Werror "$@" check_walk.cpp -o "$dir/route-spec"
"$dir/route-spec"
