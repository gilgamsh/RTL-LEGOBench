#!/usr/bin/env python3
from __future__ import annotations

import json
from pathlib import Path
import subprocess
import sys
import tempfile


def resolve_filelist(candidate: Path) -> list[Path]:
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

    benchmark = Path(__file__).resolve().parents[2]
    library = (benchmark / "library").resolve()
    manifest = json.loads((library / "manifest.json").read_text())
    public_paths = {item["path"] for item in manifest["files"]}
    files: list[Path] = []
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
            files.append(shared)
        elif local.is_file() and candidate in local.parents:
            files.append(local)
        else:
            raise SystemExit(f"missing/disallowed filelist entry: {entry}")
    return files


def main(candidate: Path) -> int:
    candidate = candidate.resolve()
    files = resolve_filelist(candidate)
    top = (candidate / "rtl/rvx.v").resolve()
    if not top.is_file() or candidate not in top.parents:
        raise SystemExit("missing top module")
    if "module rvx" not in top.read_text():
        raise SystemExit("missing top module")
    if files.count(top) != 1:
        raise SystemExit("filelist must include rtl/rvx.v exactly once")

    testbench = Path(__file__).with_name("tb_functional.sv")
    firmware = Path(__file__).with_name("private") / "gpio_test.hex"
    with tempfile.TemporaryDirectory(prefix="rvx_eval_") as td:
        output = Path(td) / "sim.out"
        build = subprocess.run(
            ["iverilog", "-g2012", "-s", "tb",
             f'-DRVX_TEST_HEX="{firmware.resolve()}"',
             "-o", str(output), *map(str, files), str(testbench)],
            capture_output=True,
            text=True,
        )
        if build.returncode:
            raise SystemExit("iverilog failed:\n" + build.stderr)
        run = subprocess.run(["vvp", str(output)], capture_output=True, text=True)
        if run.returncode or "rvx_0004 functional PASS" not in run.stdout:
            raise SystemExit(
                "functional simulation failed:\n" + run.stdout + run.stderr
            )
        print(run.stdout.strip())
    return 0


if __name__ == "__main__":
    raise SystemExit(main(Path(sys.argv[1])))
