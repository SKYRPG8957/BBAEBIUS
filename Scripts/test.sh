#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 -I Source/BBAEBIUS Tests/duel.cpp -o Saved/test-duel
Saved/test-duel
