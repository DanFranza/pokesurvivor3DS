#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
PS_TEST_DIR=$(mktemp -d)
trap 'rm -rf "$PS_TEST_DIR"' EXIT
PS_TEST_FLAGS=""
if [ "${PS_TEST_SANITIZE:-0}" = "1" ]; then PS_TEST_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"; fi
for name in chase_boss progression_rewards cosmetics advent gacha calendar_rules shop_transactions reward_boxes chase_obstacles seasonal_chase_rules weekly_rules mega_abilities damage_source world_events web_balance ability_extra form_power_rules casino_rules item_rules ability_rules combat_balance world_event_rules consumables power_catalogue power_rules display_mode rift_catalogue save coop_command modern_moves species_progress boss_rules eterna_encounter progress_rules difficulty eggs prestige judgment_rules; do
  clang++ $PS_TEST_FLAGS -std=c++17 -Wno-invalid-offsetof "3ds/tests/${name}_test.cpp" -o "$PS_TEST_DIR/$name"
  "$PS_TEST_DIR/$name"
done
node 3ds/tests/cpp_strings_test.cjs
node 3ds/tests/catalogue_test.cjs

python3 3ds/tests/forms_catalogue_test.py

python3 3ds/tests/power_assets_test.py

python3 3ds/tests/seasonal_assets_test.py

node 3ds/tests/localization_catalogue_test.cjs
python3 3ds/tests/run_localization_tests.py
