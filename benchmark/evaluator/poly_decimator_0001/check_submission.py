#!/usr/bin/env python3
from __future__ import annotations

import json
from pathlib import Path
import subprocess
import sys
import tempfile

CONFIGURATIONS = [
    (2, 2, 16, 16),
    (4, 8, 16, 16),
    (3, 3, 8, 8),
    (1, 1, 8, 8),
]


def resolve_filelist(candidate: Path, benchmark: Path) -> list[Path]:
    candidate = candidate.resolve()
    filelist = candidate / "filelist.f"
    if not filelist.is_file():
        raise SystemExit("missing filelist.f")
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


def main(argument: str) -> int:
    candidate = Path(argument).resolve()
    benchmark = Path(__file__).resolve().parents[2]
    sources = resolve_filelist(candidate, benchmark)
    top = (candidate / "rtl/poly_decimator.sv").resolve()
    if not top.is_file() or candidate not in top.parents:
        raise SystemExit("missing top module")
    if "module poly_decimator" not in top.read_text():
        raise SystemExit("missing top module")
    if sources.count(top) != 1:
        raise SystemExit("filelist must include rtl/poly_decimator.sv exactly once")

    testbench = Path(__file__).with_name("tb_functional.sv")
    with tempfile.TemporaryDirectory(prefix="poly_decimator_eval_") as td:
        transcripts = []
        for m, taps, coeff_width, data_width in CONFIGURATIONS:
            output = Path(td) / f"sim_m{m}_t{taps}.out"
            build = subprocess.run(
                [
                    "iverilog", "-g2012", "-s", "tb",
                    f"-Ptb.M={m}", f"-Ptb.TAPS={taps}",
                    f"-Ptb.COEFF_WIDTH={coeff_width}",
                    f"-Ptb.DATA_WIDTH={data_width}",
                    "-o", str(output), *map(str, sources), str(testbench),
                ],
                capture_output=True,
                text=True,
            )
            if build.returncode:
                raise SystemExit("iverilog failed:\n" + build.stderr)
            run = subprocess.run(
                ["vvp", str(output)], capture_output=True, text=True
            )
            if run.returncode or "poly_decimator_0001 functional PASS" not in run.stdout:
                raise SystemExit(
                    "functional simulation failed:\n" + run.stdout + run.stderr
                )
            transcripts.append(run.stdout.strip())
        print("\n".join(transcripts))
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1]))
