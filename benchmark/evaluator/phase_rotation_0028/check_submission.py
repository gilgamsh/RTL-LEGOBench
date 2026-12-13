#!/usr/bin/env python3
from __future__ import annotations
import hashlib,json,pathlib,subprocess,sys,tempfile
CONFIGS=((32,5,6,4,8),(64,6,8,6,10))
def resolve(candidate,benchmark):
 f=candidate/'filelist.f'
 if not f.is_file():raise SystemExit('missing candidate filelist.f')
 es=[x.strip() for x in f.read_text().splitlines() if x.strip() and not x.lstrip().startswith('#')]
 if any(pathlib.Path(x).is_absolute() for x in es):raise SystemExit('absolute path in filelist')
 candidate=candidate.resolve();out=[];lib=(benchmark/'library').resolve()
 manifest=json.loads((lib/'manifest.json').read_text());public={entry['path']:entry['sha256'] for entry in manifest['files']}
 for e in es:
  local=(candidate/e).resolve();shared=(benchmark/e).resolve()
  if e.startswith('library/'):
   if local.exists():raise SystemExit(f'candidate shadows shared library path: {e}')
   if e not in public or not shared.is_file() or lib not in shared.parents:raise SystemExit(f'missing/disallowed library entry: {e}')
   if hashlib.sha256(shared.read_bytes()).hexdigest()!=public[e]:raise SystemExit(f'shared library hash mismatch: {e}')
   out.append(shared)
  elif local.is_file() and candidate in local.parents:out.append(local)
  else:raise SystemExit(f'missing/disallowed filelist entry: {e}')
 return out
def main(arg):
 c=pathlib.Path(arg).resolve();root=pathlib.Path(__file__).resolve().parents[2];top=(c/'rtl/detect_sequence.sv').resolve()
 if not top.is_file() or c not in top.parents or 'module detect_sequence' not in top.read_text():raise SystemExit('missing top module detect_sequence')
 files=resolve(c,root)
 if files.count(top)!=1:raise SystemExit('filelist must include rtl/detect_sequence.sv exactly once')
 ev=pathlib.Path(__file__).parent
 with tempfile.TemporaryDirectory(prefix='detect_eval_') as d:
  for ns,posw,dataw,intw,thw in CONFIGS:
   out=pathlib.Path(d)/f'sim_{ns}_{dataw}.out';args=[f'-Ptb.NS={ns}',f'-Ptb.NBW_PILOT_POS={posw}',f'-Ptb.NBW_DATA_IN={dataw}',f'-Ptb.NBI_DATA_IN={intw}',f'-Ptb.NBW_TH_PROC={thw}']
   b=subprocess.run(['iverilog','-g2012','-s','tb',*args,'-o',str(out),*map(str,files),str(ev/'private/detect_sequence_golden.sv'),str(ev/'tb_functional.sv')],capture_output=True,text=True)
   if b.returncode:raise SystemExit('iverilog failed:\n'+b.stderr)
   r=subprocess.run(['vvp',str(out)],capture_output=True,text=True)
   if r.returncode:raise SystemExit(r.stdout+r.stderr)
   print(r.stdout.strip())
 return 0
if __name__=='__main__':raise SystemExit(main(sys.argv[1]))
