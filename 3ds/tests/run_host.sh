#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
PS_TEST_DIR=$(mktemp -d)
trap 'rm -rf "$PS_TEST_DIR"' EXIT
for name in display_mode rift_catalogue save coop_command modern_moves species_progress boss_rules eterna_encounter progress_rules difficulty eggs prestige judgment_rules; do
  clang++ -std=c++17 -Wno-invalid-offsetof "3ds/tests/${name}_test.cpp" -o "$PS_TEST_DIR/$name"
  "$PS_TEST_DIR/$name"
done
node 3ds/tests/catalogue_test.cjs

python3 3ds/tests/forms_catalogue_test.py
