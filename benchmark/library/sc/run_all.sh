#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
# Runs every companion pair under pairs/. Prints a per-pair verdict and exits
# non-zero if any pair fails.
set -uo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
pass=0
fail=0
skip=0

for pair in "$here"/pairs/*/; do
  name="$(basename "$pair")"
  if [ "$name" = noobs_cpu_asserts ] && [ -f "$pair/BLOCKED.md" ] && [ ! -f "$pair/pair.json" ]; then
    echo "SKIP  $name (simulation assertion support; see BLOCKED.md)"
    skip=$((skip + 1))
    continue
  fi
  mkdir -p "$pair/build"
  if "$here/run_pair.sh" "$pair" >"$pair/build/run.log" 2>&1; then
    echo "PASS  $name"
    pass=$((pass + 1))
  else
    echo "FAIL  $name   (see $pair/build/run.log)"
    fail=$((fail + 1))
  fi
done

echo "----"
echo "$pass passed, $fail failed, $skip support entries skipped"
[ "$fail" -eq 0 ]
