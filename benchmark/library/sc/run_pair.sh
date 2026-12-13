#!/usr/bin/env bash
# SPDX-License-Identifier: MIT
#
# Generic runner for one companion pair:
#   run_pair.sh <pair-dir> [work-dir]
# Use a separate writable work-dir when the library is read-only.
#
# A pair directory must contain:
#   pair.json               {module, rtl:[...], contract, params{...}}
#   tb_<module>_cycle.cpp   SystemC testbench: checks M_A vs M_P, dumps
#                           build/stim.txt + build/sc_out.txt
#   tb_<module>_cosim.sv    RTL co-simulation harness: drives the frozen RTL
#                           with build/stim.txt, compares against build/sc_out.txt
#
# Both stages must pass for the pair to count as verified.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
pair="${1:?usage: run_pair.sh <pair-dir> [work-dir]}"
pair="$(cd "$pair" && pwd)"
library="$here/.."
work="${2:-$pair}"
mkdir -p "$work"
work="$(cd "$work" && pwd)"
build="$work/build"
mkdir -p "$build"

mapfile -t rtl < <(python3 - "$pair/pair.json" <<'PY'
import json, sys
print("\n".join(json.load(open(sys.argv[1]))["rtl"]))
PY
)

mapfile -t compile_flags < <(python3 - "$pair/pair.json" "$library" <<'PY'
import json, pathlib, sys
pair = json.load(open(sys.argv[1]))
for directory in pair.get("include_dirs", []):
    print("-I" + str(pathlib.Path(sys.argv[2]) / directory))
for flag in pair.get("iverilog_flags", []):
    print(flag)
PY
)

sc_tb=("$pair"/tb_*_cycle.cpp)
cosim=("$pair"/tb_*_cosim.sv)

echo "== SystemC M_A/M_P companions ($(basename "$pair")) =="
g++ -std=c++17 -O1 -Wall -Wextra -Wno-unused-parameter \
    -I"$here/common" \
    "${sc_tb[@]}" \
    -lsystemc -o "$build/tb_sc"

(cd "$work" && "$build/tb_sc")

echo "== RTL co-simulation =="
# -I "$library/rtl": some frozen modules include a sibling header
# (e.g. noobs_cpu_defines.vh) with a bare `include`.
iverilog -g2012 -Wall -I"$library/rtl" -o "$build/tb_rtl" \
    "${compile_flags[@]}" \
    "${cosim[@]}" \
    "${rtl[@]/#/$library/}"

vvp "$build/tb_rtl" "+STIM=$build/stim.txt" "+EXP=$build/sc_out.txt"
