#!/usr/bin/env bash
set -eu
smoke_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
if [ -d "$smoke_dir/../../library" ]; then
  root=$(CDPATH= cd -- "$smoke_dir/../.." && pwd)
else
  root=$(CDPATH= cd -- "$smoke_dir/.." && pwd)
fi
candidate=${1:?usage: run.sh candidate-dir}
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
files=()
while IFS= read -r entry; do
  case "$entry" in
    ""|\#*) continue ;;
    library/*) files+=("$root/$entry") ;;
    *) files+=("$candidate/$entry") ;;
  esac
done < "$candidate/filelist.f"
iverilog -g2012 -I "$root/library/rtl" -s tb -o "$tmp/smoke.out" "${files[@]}" "$smoke_dir/tb_public_smoke.sv"
vvp "$tmp/smoke.out"
