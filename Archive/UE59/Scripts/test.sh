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
"${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 Tests/contact.cpp -o Saved/test-contact
Saved/test-contact
for check in read_opponent crowd_wave rider_balance reaction seat terraces arena_surface footing camera rival_plan face_performance face_surface loose_horse soundstage mane_rain recovery_support frame_history arena_captions spectator_focus flower_flight fall_momentum mount_stride crowd_acoustics steel_contact storm_path weapon_grip audience_wardrobe sand_wake galea shield_sight thunder_cue arena_occlusion combat_breath gate_entrance rein_tension cape_shelter veteran_crawl duel_pacing crowd_hands mount_clearance motion_comfort match_timeline ground_fight falling_blade shin_guard sword_sleeve scutum shell_corslet caliga campaign_belt signifer honor_box arena_brazier velarium sky_belt parade_door rose_garland
do
    "${CXX:-c++}" -std=c++17 -Wall -Wextra -Werror -O2 "Tests/$check.cpp" -o "Saved/test-$check"
    "Saved/test-$check"
done
