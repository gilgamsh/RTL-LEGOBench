#!/usr/bin/env python3
from __future__ import annotations
import hashlib,json,pathlib,subprocess,sys,tempfile

def resolve_filelist(candidate):
    candidate=candidate.resolve(); root=pathlib.Path(__file__).resolve().parents[2]; lib=(root/'library').resolve(); out=[]
    manifest=json.loads((lib/'manifest.json').read_text())
    public={entry['path']:entry['sha256'] for entry in manifest['files']}
    for e in (candidate/'filelist.f').read_text().splitlines():
        e=e.strip()
        if not e or e.startswith('#'): continue
        if pathlib.Path(e).is_absolute(): raise SystemExit('absolute path in filelist')
        local=(candidate/e).resolve(); shared=(root/e).resolve()
        if e.startswith('library/'):
            if local.exists(): raise SystemExit(f'candidate shadows shared library path: {e}')
            if e not in public or not shared.is_file() or lib not in shared.parents:
                raise SystemExit(f'missing/disallowed library entry: {e}')
            if hashlib.sha256(shared.read_bytes()).hexdigest()!=public[e]:
                raise SystemExit(f'shared library hash mismatch: {e}')
            out.append(shared)
        elif local.is_file() and candidate in local.parents: out.append(local)
        else: raise SystemExit(f'missing/disallowed filelist entry: {e}')
    return out

def main(candidate):
    candidate=candidate.resolve(); files=resolve_filelist(candidate); top=(candidate/'rtl/edma.sv').resolve()
    if not top.is_file() or candidate not in top.parents or 'module edma' not in top.read_text():
        raise SystemExit('missing top module')
    if files.count(top)!=1: raise SystemExit('filelist must include rtl/edma.sv exactly once')
    with tempfile.TemporaryDirectory(prefix='edma_eval_') as d:
        tb=pathlib.Path(__file__).with_name('tb_functional.sv')
        for aw in (32,64):
            pw=3*aw+8;out=pathlib.Path(d)/f'sim_{aw}.out'
            b=subprocess.run(['iverilog','-g2012','-s','tb',f'-Ptb.AW={aw}',f'-Ptb.PW={pw}',
                '-o',str(out),*map(str,files),str(tb)],capture_output=True,text=True)
            if b.returncode: raise SystemExit('iverilog failed:\n'+b.stderr)
            r=subprocess.run(['vvp',str(out)],capture_output=True,text=True)
            if r.returncode: raise SystemExit(r.stdout+r.stderr)
        print(r.stdout.strip())
if __name__=='__main__': raise SystemExit(main(pathlib.Path(sys.argv[1])))
