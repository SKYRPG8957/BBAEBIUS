#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
mkdir -p Saved
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 Tests/duel.cpp -o Saved/test-duel
Saved/test-duel
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 Tests/stress.cpp -o Saved/test-stress
Saved/test-stress
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 Tests/field.cpp -o Saved/test-field
Saved/test-field
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 Tests/campaign.cpp -o Saved/test-campaign
Saved/test-campaign
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 Tests/prologue.cpp -o Saved/test-prologue
Saved/test-prologue
