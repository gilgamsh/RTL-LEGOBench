#!/usr/bin/env python3
from __future__ import annotations
import hashlib, json, pathlib, subprocess, sys, tempfile

def resolve_filelist(candidate):
    candidate = candidate.resolve()
    candidate_root = candidate
    lines=[x.strip() for x in (candidate/'filelist.f').read_text().splitlines() if x.strip() and not x.lstrip().startswith('#')]
    if any(pathlib.Path(x).is_absolute() for x in lines): raise SystemExit('absolute path in filelist')
    root=pathlib.Path(__file__).resolve().parents[2]; lib=(root/'library').resolve(); out=[]
    manifest=json.loads((lib/'manifest.json').read_text())
    public={entry['path']:entry['sha256'] for entry in manifest['files']}
    for entry in lines:
        local=(candidate/entry).resolve(); shared=(root/entry).resolve()
        if entry.startswith('library/'):
            if local.exists(): raise SystemExit(f'candidate shadows shared library path: {entry}')
            if entry not in public or not shared.is_file() or lib not in shared.parents:
                raise SystemExit(f'missing/disallowed library entry: {entry}')
            if hashlib.sha256(shared.read_bytes()).hexdigest()!=public[entry]:
                raise SystemExit(f'shared library hash mismatch: {entry}')
            out.append(shared)
        elif local.is_file() and candidate_root in local.parents: out.append(local)
        else: raise SystemExit(f'missing/disallowed filelist entry: {entry}')
    return out

def main(candidate):
    candidate=candidate.resolve(); files=resolve_filelist(candidate); top=(candidate/'rtl/hdbn_top.sv').resolve()
    if not top.is_file() or candidate not in top.parents or 'module hdbn_top' not in top.read_text(): raise SystemExit('missing top module')
    # The candidate top must be compiled from the declared filelist; no implicit
    # source discovery or answer files are permitted.
    if files.count(top)!=1: raise SystemExit('filelist must include rtl/hdbn_top.sv exactly once')
    with tempfile.TemporaryDirectory(prefix='hdbn_eval_') as d:
        tb=pathlib.Path(__file__).with_name('tb_functional.sv')
        for encoder_type,active in ((3,1),(2,0)):
            out=pathlib.Path(d)/f'sim_{encoder_type}_{active}.out'
            b=subprocess.run(['iverilog','-g2012','-s','tb',f'-Ptb.TYPE={encoder_type}',
                f'-Ptb.ACTIVE={active}','-o',str(out),*map(str,files),str(tb)],capture_output=True,text=True)
            if b.returncode: raise SystemExit('iverilog failed:\n'+b.stderr)
            r=subprocess.run(['vvp',str(out)],capture_output=True,text=True)
            if r.returncode: raise SystemExit(r.stdout+r.stderr)
            loop_tb=pathlib.Path(__file__).with_name('tb_loopback.sv')
            loop_out=pathlib.Path(d)/f'loop_{encoder_type}_{active}.out'
            b=subprocess.run(['iverilog','-g2012','-s','tb_loopback',
                f'-Ptb_loopback.TYPE={encoder_type}',f'-Ptb_loopback.ACTIVE={active}',
                '-o',str(loop_out),*map(str,files),str(loop_tb)],capture_output=True,text=True)
            if b.returncode: raise SystemExit('loopback compile failed:\n'+b.stderr)
            r=subprocess.run(['vvp',str(loop_out)],capture_output=True,text=True)
            if r.returncode: raise SystemExit(r.stdout+r.stderr)
        print(r.stdout.strip())
if __name__=='__main__': raise SystemExit(main(pathlib.Path(sys.argv[1])))
