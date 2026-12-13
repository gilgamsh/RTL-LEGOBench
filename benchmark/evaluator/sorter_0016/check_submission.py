#!/usr/bin/env python3
import hashlib,json,pathlib,subprocess,sys,tempfile
def resolve_filelist(c):
    if not (c/'filelist.f').is_file(): raise SystemExit('missing filelist.f')
    es=[x.strip() for x in (c/'filelist.f').read_text().splitlines() if x.strip() and not x.lstrip().startswith('#')]
    if any(pathlib.Path(x).is_absolute() for x in es): raise SystemExit('absolute path in filelist')
    if len(es)!=len(set(es)): raise SystemExit('duplicate filelist entry')
    c=c.resolve();root=pathlib.Path(__file__).resolve().parents[2]; lib=(root/'library').resolve(); out=[]
    manifest=json.loads((lib/'manifest.json').read_text());public={entry['path']:entry['sha256'] for entry in manifest['files']}
    for e in es:
        p=(c/e).resolve(); s=(root/e).resolve()
        if e.startswith('library/'):
            if p.exists(): raise SystemExit(f'candidate shadows shared library path: {e}')
            if e not in public or not s.is_file() or lib not in s.parents:raise SystemExit(f'missing/disallowed library entry: {e}')
            if hashlib.sha256(s.read_bytes()).hexdigest()!=public[e]:raise SystemExit(f'shared library hash mismatch: {e}')
            out.append(s)
        elif p.is_file() and c in p.parents: out.append(p)
        else: raise SystemExit(f'missing/disallowed filelist entry: {e}')
    return out
def main(arg):
    c=pathlib.Path(arg).resolve(); fs=resolve_filelist(c); top=(c/'rtl/order_matching_engine.sv').resolve()
    if not top.is_file() or c not in top.parents or 'module order_matching_engine' not in top.read_text(): raise SystemExit('missing top module')
    if fs.count(top)!=1: raise SystemExit('filelist must include rtl/order_matching_engine.sv exactly once')
    with tempfile.TemporaryDirectory() as d:
        for width in (8,13,16):
            o=pathlib.Path(d)/f'sim_{width}.out'; b=subprocess.run(['iverilog','-g2012','-s','tb',f'-Ptb.W={width}','-o',str(o),*map(str,fs),str(pathlib.Path(__file__).with_name('tb_functional.sv'))],capture_output=True,text=True)
            if b.returncode: raise SystemExit('iverilog failed:\n'+b.stderr)
            r=subprocess.run(['vvp',str(o)],capture_output=True,text=True)
            if r.returncode or 'functional PASS' not in r.stdout: raise SystemExit(r.stdout+r.stderr)
            print(r.stdout.strip())
if __name__=='__main__': main(sys.argv[1])
