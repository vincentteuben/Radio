#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM
c++ -std=c++17 -Wall -Wextra -Werror -pedantic -I src -I src/target/null test/broadcast.cpp src/target/null/radio.cpp -o "$tmp/broadcast"
"$tmp/broadcast" "$tmp/channel.bin"
