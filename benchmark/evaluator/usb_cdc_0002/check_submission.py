#!/usr/bin/env python3
from __future__ import annotations
import hashlib,json,pathlib,subprocess,sys,tempfile
def resolve_filelist(candidate):
    candidate=candidate.resolve();root=pathlib.Path(__file__).resolve().parents[2]; entries=[x.strip() for x in (candidate/'filelist.f').read_text().splitlines() if x.strip() and not x.lstrip().startswith('#')]
    if any(pathlib.Path(x).is_absolute() for x in entries): raise SystemExit('absolute path in filelist')
    out=[]; lib=(root/'library').resolve();manifest=json.loads((lib/'manifest.json').read_text())
    public={entry['path']:entry['sha256'] for entry in manifest['files']}
    for e in entries:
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
    candidate=pathlib.Path(candidate).resolve(); files=resolve_filelist(candidate); top=(candidate/'rtl/usb_cdc.v').resolve()
    if not top.is_file() or candidate not in top.parents or 'module usb_cdc' not in top.read_text(): raise SystemExit('missing top module')
    if files.count(top)!=1: raise SystemExit('filelist must include rtl/usb_cdc.v exactly once')
    with tempfile.TemporaryDirectory(prefix='usb_cdc_eval_') as d:
        tb=pathlib.Path(__file__).with_name('tb_functional.sv')
        for channels,use_app_clk,check_attach in ((2,1,0),(1,0,1)):
            out=pathlib.Path(d)/f'sim_{channels}_{use_app_clk}.out'
            b=subprocess.run(['iverilog','-g2012','-s','tb',f'-Ptb.CHANNELS={channels}',
                f'-Ptb.USE_APP_CLK={use_app_clk}',f'-Ptb.CHECK_ATTACH={check_attach}',
                '-o',str(out),*map(str,files),str(tb)],capture_output=True,text=True)
            if b.returncode: raise SystemExit('iverilog failed:\n'+b.stderr)
            r=subprocess.run(['vvp',str(out)],capture_output=True,text=True)
            if r.returncode: raise SystemExit(r.stdout+r.stderr)
        print(r.stdout.strip())
    return 0
if __name__=='__main__': raise SystemExit(main(sys.argv[1]))
