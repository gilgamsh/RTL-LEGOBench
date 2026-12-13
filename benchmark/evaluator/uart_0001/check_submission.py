#!/usr/bin/env python3
import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile


def resolve_filelist(candidate, root):
    filelist = candidate / "filelist.f"
    if not filelist.is_file():
        raise SystemExit("missing filelist.f")
    entries = [
        line.strip()
        for line in filelist.read_text().splitlines()
        if line.strip() and not line.lstrip().startswith("#")
    ]
    candidate = candidate.resolve()
    library_root = (root / "library").resolve()
    manifest = json.loads((library_root / "manifest.json").read_text())
    public_library = {entry["path"]: entry["sha256"] for entry in manifest["files"]}
    resolved = []
    for entry in entries:
        if pathlib.Path(entry).is_absolute():
            raise SystemExit("absolute path in filelist")
        candidate_path = (candidate / entry).resolve()
        library_path = (root / entry).resolve()
        if entry.startswith("library/"):
            if candidate_path.exists():
                raise SystemExit(f"candidate shadows shared library path: {entry}")
            if entry not in public_library or not library_path.is_file() or library_root not in library_path.parents:
                raise SystemExit(f"missing/disallowed library entry: {entry}")
            if hashlib.sha256(library_path.read_bytes()).hexdigest() != public_library[entry]:
                raise SystemExit(f"shared library hash mismatch: {entry}")
            resolved.append(library_path)
        elif candidate_path.is_file() and candidate in candidate_path.parents:
            resolved.append(candidate_path)
        else:
            raise SystemExit(f"missing/disallowed filelist entry: {entry}")
    return resolved


def main(arg):
    candidate = pathlib.Path(arg).resolve()
    root = pathlib.Path(__file__).resolve().parents[2]
    top = (candidate / "rtl/uart_top.sv").resolve()
    if not top.is_file() or candidate not in top.parents or "module uart_top" not in top.read_text():
        raise SystemExit("missing top module")
    files = resolve_filelist(candidate, root)
    if files.count(top) != 1:
        raise SystemExit("filelist must include rtl/uart_top.sv exactly once")
    with tempfile.TemporaryDirectory() as directory:
        for baud_div in (0, 1, 3):
            output = pathlib.Path(directory) / f"sim_{baud_div}.out"
            build = subprocess.run(
                ["iverilog", "-g2012", "-s", "tb", f"-Ptb.BAUD_DIV={baud_div}", "-o", str(output),
                 *map(str, files), str(pathlib.Path(__file__).with_name("tb_functional.sv"))],
                capture_output=True, text=True)
            if build.returncode:
                raise SystemExit("iverilog failed:\n" + build.stderr)
            run = subprocess.run(["vvp", str(output)], capture_output=True, text=True)
            if run.returncode:
                raise SystemExit(run.stdout + run.stderr)
            print(run.stdout.strip())


if __name__ == "__main__":
    main(sys.argv[1])
