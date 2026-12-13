#!/usr/bin/env python3
from __future__ import annotations

import json
from pathlib import Path
import subprocess
import sys
import tempfile

CONFIGURATIONS = [
    (bit_width, reference_count, label_width)
    for bit_width in (4, 10, 8, 32)
    for reference_count in (4, 8)
    for label_width in (4, 8)
] + [(1, 1, 1), (5, 3, 3)]


def resolve_filelist(candidate: Path, benchmark: Path) -> list[Path]:
    candidate = candidate.resolve()
    filelist = candidate / "filelist.f"
    if not filelist.is_file():
        raise SystemExit("missing candidate filelist.f")
    entries = [
        line.strip()
        for line in filelist.read_text().splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    ]
    if any(Path(entry).is_absolute() for entry in entries):
        raise SystemExit("absolute path in filelist")

    library = (benchmark / "library").resolve()
    manifest = json.loads((library / "manifest.json").read_text())
    public_paths = {item["path"] for item in manifest["files"]}
    sources: list[Path] = []
    for entry in entries:
        local = (candidate / entry).resolve()
        if entry.startswith("library/"):
            shared = (benchmark / entry).resolve()
            if local.exists():
                raise SystemExit(f"candidate shadows shared library path: {entry}")
            if entry not in public_paths:
                raise SystemExit(f"shared library entry is not in manifest: {entry}")
            if not shared.is_file() or library not in shared.parents:
                raise SystemExit(f"missing/disallowed shared library entry: {entry}")
            sources.append(shared)
        elif local.is_file() and candidate in local.parents:
            sources.append(local)
        else:
            raise SystemExit(f"missing/disallowed filelist entry: {entry}")
    return sources


def main(candidate_arg: str) -> int:
    candidate = Path(candidate_arg).resolve()
    benchmark = Path(__file__).resolve().parents[2]
    sources = resolve_filelist(candidate, benchmark)
    top = (candidate / "rtl/Adaptive_Binary_Pattern_Classifier.sv").resolve()
    if not top.is_file() or candidate not in top.parents:
        raise SystemExit("missing top module Adaptive_Binary_Pattern_Classifier")
    if "module Adaptive_Binary_Pattern_Classifier" not in top.read_text():
        raise SystemExit("missing top module Adaptive_Binary_Pattern_Classifier")
    if sources.count(top) != 1:
        raise SystemExit(
            "filelist must include rtl/Adaptive_Binary_Pattern_Classifier.sv exactly once"
        )

    testbench = Path(__file__).with_name("tb_functional.sv")
    with tempfile.TemporaryDirectory(prefix="classifier_eval_") as directory:
        transcripts = []
        for bit_width, reference_count, label_width in CONFIGURATIONS:
            output = Path(directory) / (
                f"sim_bw{bit_width}_rc{reference_count}_lw{label_width}.out"
            )
            build = subprocess.run(
                [
                    "iverilog", "-g2012", "-s", "tb",
                    f"-Ptb.BIT_WIDTH={bit_width}",
                    f"-Ptb.REFERENCE_COUNT={reference_count}",
                    f"-Ptb.LABEL_WIDTH={label_width}",
                    "-o", str(output), *map(str, sources), str(testbench),
                ],
                capture_output=True,
                text=True,
            )
            if build.returncode:
                raise SystemExit("iverilog failed:\n" + build.stderr)
            simulation = subprocess.run(
                ["vvp", str(output)], capture_output=True, text=True
            )
            if (
                simulation.returncode
                or "Min_Hamming_Distance_Finder_0003 functional PASS"
                not in simulation.stdout
            ):
                raise SystemExit(
                    "functional simulation failed:\n"
                    + simulation.stdout
                    + simulation.stderr
                )
            transcripts.append(simulation.stdout.strip())
        print("\n".join(transcripts))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1]))
