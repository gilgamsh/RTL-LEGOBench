#!/usr/bin/env python3
from __future__ import annotations
import hashlib,pathlib,subprocess,sys,tempfile,json
def resolve_filelist(c):
    es=[x.strip() for x in (c/'filelist.f').read_text().splitlines() if x.strip() and not x.lstrip().startswith('#')]
    if any(pathlib.Path(x).is_absolute() for x in es):raise SystemExit('absolute path in filelist')
    c=c.resolve();root=pathlib.Path(__file__).resolve().parents[2]; lib=(root/'library').resolve(); out=[]
    manifest=json.loads((lib/'manifest.json').read_text())
    public={entry['path']:entry['sha256'] for entry in manifest['files']}
    for e in es:
        l=(c/e).resolve();s=(root/e).resolve()
        if e.startswith('library/'):
            if l.exists():raise SystemExit(f'candidate shadows shared library path: {e}')
            if e not in public or not s.is_file() or lib not in s.parents:
                raise SystemExit(f'missing/disallowed library entry: {e}')
            if hashlib.sha256(s.read_bytes()).hexdigest()!=public[e]:
                raise SystemExit(f'shared library hash mismatch: {e}')
            out.append(s)
        elif l.is_file() and c in l.parents:out.append(l)
        else:raise SystemExit(f'missing/disallowed filelist entry: {e}')
    return out
def main(arg):
    c=pathlib.Path(arg).resolve();files=resolve_filelist(c);top=(c/'rtl/low_power_channel.sv').resolve()
    if not top.is_file() or c not in top.parents or 'module low_power_channel' not in top.read_text():raise SystemExit('missing top module')
    if files.count(top)!=1:raise SystemExit('filelist must include rtl/low_power_channel.sv exactly once')
    with tempfile.TemporaryDirectory(prefix='low_power_eval_') as d:
        tb=pathlib.Path(__file__).with_name('tb_functional.sv')
        for depth,data_w in ((2,5),(8,8),(16,16)):
            out=pathlib.Path(d)/f'sim{depth}.out';b=subprocess.run(['iverilog','-g2012','-s','tb',f'-Ptb.DEPTH={depth}',f'-Ptb.DATA_W={data_w}','-o',str(out),*map(str,files),str(tb)],capture_output=True,text=True)
            if b.returncode:raise SystemExit('iverilog failed:\n'+b.stderr)
            r=subprocess.run(['vvp',str(out)],capture_output=True,text=True)
            if r.returncode:raise SystemExit(r.stdout+r.stderr)
            print(r.stdout.strip())
if __name__=='__main__':raise SystemExit(main(sys.argv[1]))
