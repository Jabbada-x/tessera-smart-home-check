#!/bin/bash
set -eu
cd "$(dirname "$0")"
out=$(mktemp)
trap 'rm -f "$out"' EXIT
g++ -std=c++17 -Wall -Wextra -Werror rules.cpp -o "$out"
"$out"
echo "Smart Home Check OK"
