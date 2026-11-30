#!/usr/bin/env python3
import concurrent.futures,json,subprocess,sys,os
from pathlib import Path
root=Path(__file__).resolve().parents[1]
out=root / 'log' / 'verification'
out.mkdir(parents=True, exist_ok=True)
launches=[];libraries={}
for pkg in (root/'install').iterdir():
 if not pkg.is_dir():continue
 for file in (pkg/'share'/pkg.name/'launch').rglob('*.py'):
  if 'def generate_launch_description' in file.read_text():launches.append((pkg.name,file.name))
 for file in (pkg/'lib').rglob('*'):
  if file.is_file() and '.so' in file.name:
   resolved=file.resolve()
   if resolved in libraries:continue
   with resolved.open('rb') as f:magic=f.read(4)
   if magic==b'\x7fELF':libraries[resolved]=str(file)

def launch_check(item):
 pkg,name=item
 try:
  r=subprocess.run(['ros2','launch',pkg,name,'--show-args'],capture_output=True,text=True,timeout=25)
  return {'package':pkg,'launch':name,'status':r.returncode,'error':r.stderr[-1800:] if r.returncode else ''}
 except subprocess.TimeoutExpired:return {'package':pkg,'launch':name,'status':124,'error':'timeout'}
def lib_check(item):
 r=subprocess.run(['ldd',item],capture_output=True,text=True)
 return {'path':item,'missing':[s.strip() for s in r.stdout.splitlines() if 'not found' in s]}
with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
 launch_results=list(pool.map(launch_check,launches));lib_results=list(pool.map(lib_check,libraries.values()))
result={'launches':launch_results,'libraries':lib_results}
(out/'runtime-audit.json').write_text(json.dumps(result,ensure_ascii=False,indent=2)+'\n')
failures=[x for x in launch_results if x['status']]+[x for x in lib_results if x['missing']]
print('Launches',len(launch_results),'libraries',len(lib_results),'failures',len(failures))
print(json.dumps(failures,ensure_ascii=False,indent=2))
sys.exit(bool(failures))
