#!/usr/bin/env python3
# SPDX-License-Identifier: MIT
"""Coverage audit: which frozen-library RTL modules have a companion pair?

    python3 benchmark/library/sc/audit.py [--json]

A module counts as covered when `pairs/<name>/pair.json` exists. Whether the
pair actually passes is not tracked here; run `run_all.sh` for that.
"""
import json
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parent
library = root.parent

rtl_modules = sorted(
    p.stem for p in (library / "rtl").iterdir() if p.suffix in (".sv", ".v")
)
paired = sorted(p.parent.name for p in (root / "pairs").glob("*/pair.json"))
paired_set = set(paired)
missing = [m for m in rtl_modules if m not in paired_set]
promotion = library / "verify/cbb/promotion.json"
promoted = []
support = []
if promotion.is_file():
    record = json.loads(promotion.read_text())
    promoted = sorted(m for component in record["components"] for m in component["modules"])
    support = sorted(m for component in record["components"] for m in component.get("support_modules", []))
missing_promoted = [m for m in promoted if m not in paired_set]
original_paired = sorted(paired_set.intersection(rtl_modules))

if "--json" in sys.argv:
    print(json.dumps({"original_rtl_files": len(rtl_modules),
                      "original_paired": original_paired, "original_missing": missing,
                      "promoted_modules": len(promoted), "promoted_missing": missing_promoted,
                      "promoted_support_modules": support,
                      "total_pairs": len(paired), "paired": paired}, indent=2))
else:
    print(f"original RTL file entries paired: {len(original_paired)}/{len(rtl_modules)}")
    print("original missing: " + " ".join(missing))
    print(f"promoted CBB modules paired: {len(promoted)-len(missing_promoted)}/{len(promoted)}")
    print("promoted missing: " + " ".join(missing_promoted))
    print(f"total pairs: {len(paired)}; promoted support modules: {', '.join(support)}")
