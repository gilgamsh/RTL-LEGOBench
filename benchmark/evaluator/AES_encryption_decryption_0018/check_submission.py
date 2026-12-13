#!/usr/bin/env python3
from __future__ import annotations
import hashlib, json, pathlib, subprocess, tempfile

def main(candidate: pathlib.Path) -> int:
    candidate = candidate.resolve()
    fl = candidate / "filelist.f"
    if not fl.is_file(): raise SystemExit("missing filelist.f")
    entries = [x.strip() for x in fl.read_text().splitlines() if x.strip() and not x.lstrip().startswith("#")]
    if any(pathlib.Path(x).is_absolute() for x in entries): raise SystemExit("absolute path in filelist")
    root = pathlib.Path(__file__).resolve().parents[2]
    lib = (root / "library").resolve(); files=[]
    manifest=json.loads((lib/"manifest.json").read_text())
    public={item["path"]:item["sha256"] for item in manifest["files"]}
    for entry in entries:
        local=(candidate/entry).resolve(); shared=(root/entry).resolve()
        if entry.startswith("library/"):
            if local.exists():
                raise SystemExit(f"candidate shadows shared library path: {entry}")
            if entry not in public or not shared.is_file() or lib not in shared.parents:
                raise SystemExit(f"missing/disallowed library entry: {entry}")
            if hashlib.sha256(shared.read_bytes()).hexdigest()!=public[entry]:
                raise SystemExit(f"shared library hash mismatch: {entry}")
            files.append(shared)
        elif local.is_file() and candidate in local.parents:
            files.append(local)
        else: raise SystemExit(f"missing/disallowed filelist entry: {entry}")
    top=candidate/"rtl/padding_top.sv"
    if not top.is_file() or candidate not in top.resolve().parents or "module padding_top" not in top.read_text(): raise SystemExit("missing top module")
    if top.resolve() not in files: raise SystemExit("candidate top is not present in filelist.f")
    tb=pathlib.Path(__file__).with_name("tb_functional.sv")
    with tempfile.TemporaryDirectory(prefix="aes0018_") as td:
        out=pathlib.Path(td)/"sim.out"
        oracle=pathlib.Path(__file__).with_name("private")/"padding_top_oracle.sv"
        b=subprocess.run(["iverilog","-g2012","-s","tb","-o",str(out),*map(str,files),str(oracle),str(tb)],capture_output=True,text=True)
        if b.returncode: raise SystemExit("iverilog failed:\n"+b.stderr)
        r=subprocess.run(["vvp",str(out)],capture_output=True,text=True)
        if r.returncode: raise SystemExit("functional simulation failed:\n"+r.stdout+r.stderr)
        print(r.stdout.strip())
    return 0
if __name__ == "__main__":
    import sys
    raise SystemExit(main(pathlib.Path(sys.argv[1])))
