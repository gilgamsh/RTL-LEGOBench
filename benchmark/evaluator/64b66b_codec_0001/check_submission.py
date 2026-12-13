#!/usr/bin/env python3
from pathlib import Path
import hashlib
import json
import subprocess
import sys
import tempfile

def main(candidate: Path) -> int:
    candidate = candidate.resolve()
    entries = [x.strip() for x in (candidate / "filelist.f").read_text().splitlines() if x.strip()]
    if any(Path(x).is_absolute() for x in entries):
        raise SystemExit("absolute path in filelist")
    root = candidate.resolve()
    shared = Path(__file__).resolve().parents[2]
    library = (shared / "library").resolve()
    manifest = json.loads((library / "manifest.json").read_text())
    public_paths = {item["path"]: item["sha256"] for item in manifest["files"]}
    files = []
    for x in entries:
        local = (root / x).resolve()
        if x.startswith("library/"):
            public = (shared / x).resolve()
            if local.exists():
                raise SystemExit(f"candidate shadows shared library path: {x}")
            if x not in public_paths or not public.is_file() or library not in public.parents:
                raise SystemExit(f"missing/disallowed shared library entry: {x}")
            if hashlib.sha256(public.read_bytes()).hexdigest() != public_paths[x]:
                raise SystemExit(f"shared library hash mismatch: {x}")
            files.append(public)
        elif local.is_file() and candidate in local.parents:
            files.append(local)
        else:
            raise SystemExit(f"missing/disallowed filelist entry: {x}")
    top = candidate / "rtl/top_64b66b_codec.sv"
    if not top.is_file() or "module top_64b66b_codec" not in top.read_text():
        raise SystemExit("missing top")
    if top.resolve() not in files:
        raise SystemExit("candidate top is not present in filelist.f")
    tb = Path(__file__).with_name("tb_functional.sv")
    with tempfile.TemporaryDirectory(prefix="64b66b_eval_") as td:
        out = Path(td) / "sim.out"
        cmd = ["iverilog", "-g2012", "-s", "tb", "-o", str(out), *[str(p) for p in files], str(tb)]
        build = subprocess.run(cmd, capture_output=True, text=True)
        if build.returncode:
            raise SystemExit("iverilog failed:\n" + build.stderr)
        run = subprocess.run(["vvp", str(out)], capture_output=True, text=True)
        if run.returncode:
            raise SystemExit("functional simulation failed:\n" + run.stdout + run.stderr)
        print(run.stdout.strip())
    return 0

if __name__ == "__main__":
    raise SystemExit(main(Path(sys.argv[1])))
