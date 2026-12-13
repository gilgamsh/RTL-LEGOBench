#!/usr/bin/env python3
from __future__ import annotations

import os
import json
import pathlib
import shutil
import subprocess
import sys
import tempfile


def resolve_filelist(candidate: pathlib.Path) -> list[pathlib.Path]:
    entries = [
        line.strip()
        for line in (candidate / "filelist.f").read_text().splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    ]
    if any(pathlib.Path(entry).is_absolute() for entry in entries):
        raise SystemExit("absolute path in filelist")
    if len(entries) != len(set(entries)):
        raise SystemExit("duplicate filelist entry")
    candidate = candidate.resolve()
    benchmark = pathlib.Path(__file__).resolve().parents[2]
    library_root = (benchmark / "library").resolve()
    manifest = json.loads((library_root / "manifest.json").read_text())
    public_library = {entry["path"]: entry["sha256"] for entry in manifest["files"]}
    files: list[pathlib.Path] = []
    for entry in entries:
        local = (candidate / entry).resolve()
        shared = (benchmark / entry).resolve()
        if entry.startswith("library/"):
            if local.exists():
                raise SystemExit(f"candidate shadows shared library path: {entry}")
            if entry not in public_library or not shared.is_file() or library_root not in shared.parents:
                raise SystemExit(f"missing/disallowed library entry: {entry}")
            import hashlib
            actual = hashlib.sha256(shared.read_bytes()).hexdigest()
            if actual != public_library[entry]:
                raise SystemExit(f"shared library hash mismatch: {entry}")
            files.append(shared)
        elif local.is_file() and candidate in local.parents:
            files.append(local)
        else:
            raise SystemExit(f"missing/disallowed filelist entry: {entry}")
    return files


def main(candidate: pathlib.Path) -> int:
    files = resolve_filelist(candidate)
    candidate = candidate.resolve()
    top = (candidate / "rtl/des3_enc.sv").resolve()
    if not top.is_file() or "module des3_enc" not in top.read_text():
        raise SystemExit("missing top module")
    if files.count(top) != 1:
        raise SystemExit("filelist must include rtl/des3_enc.sv exactly once")
    if shutil.which("iverilog") is None:
        raise SystemExit("iverilog is required")

    from cocotb_tools.runner import get_runner

    evaluator = pathlib.Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory(prefix="des0005_eval_") as directory:
        work = pathlib.Path(directory)
        executable = work / "functional.out"
        build = subprocess.run(
            ["iverilog", "-g2012", "-s", "tb", "-o", str(executable),
             *map(str, files), str(evaluator / "tb_functional.sv")],
            capture_output=True,
            text=True,
        )
        if build.returncode:
            raise SystemExit("functional compile failed:\n" + build.stderr)
        simulation = subprocess.run(["vvp", str(executable)], capture_output=True, text=True)
        if simulation.returncode or "DES_0005 functional PASS" not in simulation.stdout:
            raise SystemExit("functional simulation failed:\n" + simulation.stdout + simulation.stderr)
        test = work / "test_des3_enc.py"
        test.write_text((evaluator / "test_des3_enc.py").read_text())
        env = {"PYTHONPATH": str(evaluator) + os.pathsep + str(work)}
        runner = get_runner("icarus")
        runner.build(
            verilog_sources=[str(path) for path in files],
            hdl_toplevel="des3_enc",
            build_dir=work / "sim_build",
            always=True,
            clean=True,
            timescale=("1ns", "1ns"),
        )
        result = runner.test(
            test_module="test_des3_enc",
            hdl_toplevel="des3_enc",
            hdl_toplevel_lang="verilog",
            test_dir=work,
            build_dir=work / "sim_build",
            extra_env=env,
            results_xml=work / "results.xml",
        )
        result_path = pathlib.Path(result) if result else work / "results.xml"
        report = result_path.read_text(errors="replace")
        if "<failure" in report or "<error" in report:
            raise SystemExit("CVDP harness tests failed")
    print("DES_0005 CVDP harness PASS")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(pathlib.Path(sys.argv[1])))
