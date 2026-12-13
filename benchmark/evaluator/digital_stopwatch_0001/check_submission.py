#!/usr/bin/env python3
from __future__ import annotations
import pathlib, subprocess, sys, tempfile, json, hashlib

def resolve_filelist(candidate: pathlib.Path) -> list[pathlib.Path]:
    lines=[x.strip() for x in (candidate/"filelist.f").read_text().splitlines() if x.strip() and not x.lstrip().startswith("#")]
    if any(pathlib.Path(x).is_absolute() for x in lines): raise SystemExit("absolute path in filelist")
    candidate=candidate.resolve()
    root=pathlib.Path(__file__).resolve().parents[2]; lib=(root/"library").resolve(); out=[]
    manifest=json.loads((lib/"manifest.json").read_text())
    public={entry["path"]:entry["sha256"] for entry in manifest["files"]}
    for e in lines:
        local=(candidate/e).resolve(); shared=(root/e).resolve()
        if e.startswith("library/"):
            if local.exists(): raise SystemExit(f"candidate shadows shared library path: {e}")
            if e not in public or not shared.is_file() or lib not in shared.parents:
                raise SystemExit(f"missing/disallowed library entry: {e}")
            if hashlib.sha256(shared.read_bytes()).hexdigest()!=public[e]:
                raise SystemExit(f"shared library hash mismatch: {e}")
            out.append(shared)
        elif local.is_file() and candidate in local.parents: out.append(local)
        else: raise SystemExit(f"missing/disallowed filelist entry: {e}")
    return out

def main(candidate: pathlib.Path) -> int:
    candidate=candidate.resolve(); files=resolve_filelist(candidate)
    top=(candidate/"rtl/dig_stopwatch_top.sv").resolve()
    if not top.is_file() or candidate not in top.parents or "module dig_stopwatch_top" not in top.read_text(): raise SystemExit("missing top module")
    if files.count(top)!=1: raise SystemExit("filelist must include rtl/dig_stopwatch_top.sv exactly once")
    with tempfile.TemporaryDirectory(prefix="stopwatch_eval_") as d:
        out=pathlib.Path(d)/"sim.out"; tb=pathlib.Path(__file__).with_name("tb_functional.sv")
        b=subprocess.run(["iverilog","-g2012","-s","tb","-o",str(out),*map(str,files),str(tb)],capture_output=True,text=True)
        if b.returncode: raise SystemExit("iverilog failed:\n"+b.stderr)
        r=subprocess.run(["vvp",str(out)],capture_output=True,text=True)
        if r.returncode: raise SystemExit(r.stdout+r.stderr)
        divider_tb=pathlib.Path(__file__).with_name("tb_divider.sv")
        for clk_freq in (3,50,100,200):
            divider_out=pathlib.Path(d)/f"divider_{clk_freq}.out"
            b=subprocess.run(["iverilog","-g2012","-s","tb_divider",
                f"-Ptb_divider.CLK_FREQ={clk_freq}","-o",str(divider_out),
                *map(str,files),str(divider_tb)],capture_output=True,text=True)
            if b.returncode: raise SystemExit("divider compile failed:\n"+b.stderr)
            r=subprocess.run(["vvp",str(divider_out)],capture_output=True,text=True)
            if r.returncode: raise SystemExit(r.stdout+r.stderr)
        print(r.stdout.strip())
    return 0
if __name__ == "__main__": raise SystemExit(main(pathlib.Path(sys.argv[1])))
