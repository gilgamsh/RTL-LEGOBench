#!/usr/bin/env python3
from __future__ import annotations
import hashlib, json, pathlib, subprocess, sys, tempfile
def resolve_filelist(candidate):
    lines=[x.strip() for x in (candidate/"filelist.f").read_text().splitlines() if x.strip() and not x.lstrip().startswith("#")]
    if any(pathlib.Path(x).is_absolute() for x in lines): raise SystemExit("absolute path in filelist")
    candidate=candidate.resolve()
    root=pathlib.Path(__file__).resolve().parents[2]; lib=(root/"library").resolve(); out=[]
    manifest=json.loads((lib/"manifest.json").read_text())
    public={entry["path"]:entry["sha256"] for entry in manifest["files"]}
    for e in lines:
        l=(candidate/e).resolve(); s=(root/e).resolve()
        if e.startswith("library/"):
            if l.exists(): raise SystemExit(f"candidate shadows shared library path: {e}")
            if e not in public or not s.is_file() or lib not in s.parents:
                raise SystemExit(f"missing/disallowed library entry: {e}")
            if hashlib.sha256(s.read_bytes()).hexdigest()!=public[e]:
                raise SystemExit(f"shared library hash mismatch: {e}")
            out.append(s)
        elif l.is_file() and candidate in l.parents: out.append(l)
        else: raise SystemExit(f"missing/disallowed filelist entry: {e}")
    return out
def main(candidate):
    candidate=candidate.resolve(); files=resolve_filelist(candidate); top=(candidate/"rtl/event_array.sv").resolve()
    if not top.is_file() or candidate not in top.parents or "module event_array" not in top.read_text(): raise SystemExit("missing top module")
    if files.count(top)!=1: raise SystemExit("filelist must include rtl/event_array.sv exactly once")
    with tempfile.TemporaryDirectory(prefix="event_eval_") as d:
        out=pathlib.Path(d)/"sim.out"; tb=pathlib.Path(__file__).with_name("tb_functional.sv")
        b=subprocess.run(["iverilog","-g2012","-s","tb","-o",str(out),*map(str,files),str(tb)],capture_output=True,text=True)
        if b.returncode: raise SystemExit("iverilog failed:\n"+b.stderr)
        r=subprocess.run(["vvp",str(out)],capture_output=True,text=True)
        if r.returncode: raise SystemExit(r.stdout+r.stderr)
        param_tb=pathlib.Path(__file__).with_name("tb_parameterized.sv")
        configs=((4,4,2,4,4,2),(8,4,2,5,8,3),(4,8,3,6,4,2))
        for index,(rows,cols,nbwc,width,events,nbwe) in enumerate(configs):
            param_out=pathlib.Path(d)/f"param_{index}.out"
            overrides=[f"-Ptb_parameterized.R={rows}",f"-Ptb_parameterized.C={cols}",
                f"-Ptb_parameterized.NBWC={nbwc}",f"-Ptb_parameterized.S={width}",
                f"-Ptb_parameterized.E={events}",f"-Ptb_parameterized.NBWE={nbwe}"]
            b=subprocess.run(["iverilog","-g2012","-s","tb_parameterized",*overrides,
                "-o",str(param_out),*map(str,files),str(param_tb)],capture_output=True,text=True)
            if b.returncode: raise SystemExit("parameterized compile failed:\n"+b.stderr)
            r=subprocess.run(["vvp",str(param_out)],capture_output=True,text=True)
            if r.returncode: raise SystemExit(r.stdout+r.stderr)
        print(r.stdout.strip())
    return 0
if __name__ == "__main__": raise SystemExit(main(pathlib.Path(sys.argv[1])))
