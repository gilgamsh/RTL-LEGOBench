#!/usr/bin/env python3
from __future__ import annotations
import hashlib,json,pathlib,subprocess,sys,tempfile

WIDTHS=(5,6,8,10)

def resolve_filelist(candidate,benchmark):
    filelist=candidate/'filelist.f'
    if not filelist.is_file(): raise SystemExit('missing candidate filelist.f')
    entries=[x.strip() for x in filelist.read_text().splitlines() if x.strip() and not x.lstrip().startswith('#')]
    if any(pathlib.Path(x).is_absolute() for x in entries): raise SystemExit('absolute path in filelist')
    candidate=candidate.resolve();library=(benchmark/'library').resolve();out=[]
    manifest=json.loads((library/'manifest.json').read_text())
    public={entry['path']:entry['sha256'] for entry in manifest['files']}
    for entry in entries:
        local=(candidate/entry).resolve();shared=(benchmark/entry).resolve()
        if entry.startswith('library/'):
            if local.exists(): raise SystemExit(f'candidate shadows shared library path: {entry}')
            if entry not in public or not shared.is_file() or library not in shared.parents:
                raise SystemExit(f'missing/disallowed library entry: {entry}')
            if hashlib.sha256(shared.read_bytes()).hexdigest()!=public[entry]:
                raise SystemExit(f'shared library hash mismatch: {entry}')
            out.append(shared)
        elif local.is_file() and candidate in local.parents: out.append(local)
        else: raise SystemExit(f'missing/disallowed filelist entry: {entry}')
    return out

def main(arg):
    candidate=pathlib.Path(arg).resolve();benchmark=pathlib.Path(__file__).resolve().parents[2]
    top=(candidate/'rtl/phase_rotation_viterbi.sv').resolve()
    if not top.is_file() or candidate not in top.parents or 'module phase_rotation_viterbi' not in top.read_text(): raise SystemExit('missing top module phase_rotation_viterbi')
    sources=resolve_filelist(candidate,benchmark)
    if sources.count(top)!=1: raise SystemExit('filelist must include rtl/phase_rotation_viterbi.sv exactly once')
    evaluator=pathlib.Path(__file__).parent
    with tempfile.TemporaryDirectory(prefix='phase_eval_') as directory:
        for width in WIDTHS:
            output=pathlib.Path(directory)/f'sim_w{width}.out'
            build=subprocess.run(['iverilog','-g2012','-s','tb',f'-Ptb.NBW_IN={width}',f'-Ptb.NBW_OUT={width*4}','-o',str(output),*map(str,sources),str(evaluator/'private/phase_rotation_viterbi_golden.sv'),str(evaluator/'tb_functional.sv')],capture_output=True,text=True)
            if build.returncode: raise SystemExit('iverilog failed:\n'+build.stderr)
            run=subprocess.run(['vvp',str(output)],capture_output=True,text=True)
            if run.returncode: raise SystemExit(run.stdout+run.stderr)
            print(run.stdout.strip())
    return 0
if __name__=='__main__': raise SystemExit(main(sys.argv[1]))
