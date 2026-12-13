#!/usr/bin/env python3
from __future__ import annotations

import hashlib
import json
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile


CONFIGURATIONS = ((1, 1), (1, 3), (8, 1), (8, 2), (8, 3), (8, 4), (8, 9), (17, 5))
TOP_MODULE = re.compile(r"(?m)^\s*module\s+Min_Hamming_Distance_Finder\b")


def sha256(path: pathlib.Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def load_manifest(benchmark: pathlib.Path) -> dict[str, str]:
    try:
        manifest = json.loads(
            (benchmark / "library/manifest.json").read_text(encoding="utf-8")
        )
    except (OSError, json.JSONDecodeError) as error:
        raise SystemExit(f"invalid library manifest: {error}") from error
    if manifest.get("schema") != "library_manifest/v1":
        raise SystemExit("unsupported library manifest schema")
    entries = manifest.get("files")
    if not isinstance(entries, list):
        raise SystemExit("library manifest files must be a list")
    allowed: dict[str, str] = {}
    for item in entries:
        if not isinstance(item, dict):
            raise SystemExit("invalid library manifest file entry")
        path, digest = item.get("path"), item.get("sha256")
        if not isinstance(path, str) or not isinstance(digest, str):
            raise SystemExit("invalid library manifest path or digest")
        if not path.startswith(
            ("library/rtl/", "library/contracts/", "library/verify/", "library/sc/")
        ):
            raise SystemExit(f"invalid public library manifest path: {path}")
        if path in allowed:
            raise SystemExit(f"duplicate library manifest path: {path}")
        allowed[path] = digest
    view = hashlib.sha256()
    for path in sorted(allowed):
        view.update(path.encode("utf-8"))
        view.update(b"\0")
        view.update(allowed[path].encode("ascii"))
        view.update(b"\n")
    if manifest.get("view_hash") != view.hexdigest():
        raise SystemExit("library manifest view_hash mismatch")
    return allowed


def resolve_filelist(candidate: pathlib.Path) -> list[pathlib.Path]:
    filelist = candidate / "filelist.f"
    if not filelist.is_file():
        raise SystemExit("missing filelist.f")
    entries = [
        line.strip()
        for line in filelist.read_text(encoding="utf-8").splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    ]
    if not entries:
        raise SystemExit("filelist.f is empty")
    if any(pathlib.Path(entry).is_absolute() for entry in entries):
        raise SystemExit("absolute path in filelist")
    if len(entries) != len(set(entries)):
        raise SystemExit("duplicate filelist entry")

    candidate = candidate.resolve()
    benchmark = pathlib.Path(__file__).resolve().parents[2]
    library_root = (benchmark / "library").resolve()
    allowed = load_manifest(benchmark)
    files: list[pathlib.Path] = []
    for entry in entries:
        if entry.startswith("library/"):
            if (candidate / entry).exists():
                raise SystemExit(f"candidate shadows frozen library path: {entry}")
            if entry not in allowed:
                raise SystemExit(f"library file is not in the shared manifest: {entry}")
            shared = (benchmark / entry).resolve()
            if not shared.is_file() or library_root not in shared.parents:
                raise SystemExit(f"missing/disallowed library file: {entry}")
            if sha256(shared) != allowed[entry]:
                raise SystemExit(f"frozen library modified: {entry}")
            files.append(shared)
            continue
        local = (candidate / entry).resolve()
        if not local.is_file() or candidate not in local.parents:
            raise SystemExit(f"missing/disallowed candidate file: {entry}")
        files.append(local)
    return files


def main(candidate: pathlib.Path) -> int:
    if shutil.which("iverilog") is None or shutil.which("vvp") is None:
        raise SystemExit("iverilog and vvp are required")
    candidate = candidate.resolve()
    files = resolve_filelist(candidate)
    top = (candidate / "rtl/Min_Hamming_Distance_Finder.sv").resolve()
    if not top.is_file() or candidate not in top.parents:
        raise SystemExit("missing rtl/Min_Hamming_Distance_Finder.sv")
    if top not in files:
        raise SystemExit("candidate top is not present in filelist.f")
    declarations = sum(
        len(TOP_MODULE.findall(path.read_text(encoding="utf-8", errors="ignore")))
        for path in files
    )
    if declarations != 1 or not TOP_MODULE.search(
        top.read_text(encoding="utf-8", errors="ignore")
    ):
        raise SystemExit(
            "filelist must contain exactly one candidate Min_Hamming_Distance_Finder module"
        )

    testbench = pathlib.Path(__file__).with_name("tb_functional.sv")
    with tempfile.TemporaryDirectory(prefix="hamming_eval_") as directory:
        for bit_width, reference_count in CONFIGURATIONS:
            executable = pathlib.Path(directory) / f"bw{bit_width}_rc{reference_count}.out"
            build = subprocess.run(
                [
                    "iverilog", "-g2012", "-s", "tb",
                    f"-Ptb.BIT_WIDTH={bit_width}",
                    f"-Ptb.REFERENCE_COUNT={reference_count}",
                    "-o", str(executable), *map(str, files), str(testbench),
                ],
                capture_output=True,
                text=True,
            )
            if build.returncode:
                raise SystemExit("functional compile failed:\n" + build.stderr)
            simulation = subprocess.run(
                ["vvp", str(executable)], capture_output=True, text=True
            )
            if (
                simulation.returncode
                or "Min_Hamming_Distance_Finder_0001 functional PASS"
                not in simulation.stdout
            ):
                raise SystemExit(
                    "functional simulation failed:\n"
                    + simulation.stdout
                    + simulation.stderr
                )
            print(simulation.stdout.strip())
    return 0


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: check_submission.py candidate-dir")
    raise SystemExit(main(pathlib.Path(sys.argv[1])))
