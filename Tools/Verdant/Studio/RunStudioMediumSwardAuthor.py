"""Read-only exact admission or explicitly reviewed serial private native author+fresh."""
from pathlib import Path
import argparse,hashlib,importlib.util,json,os,re,shutil,subprocess,sys,time
R=Path(r'D:\UnwrittenLands');E=R/'Evidence';STAGE=R/'StudioMediumSwardNativeReview';RESULT=E/'studio-medium-sward-native-author-fresh-result.json';SCRIPT=Path(__file__).resolve().with_name('AuthorStudioMediumSward.py');OLD_DRIVER=E/'studio-meadow-native-author-fresh-next.py';OLD_SHA='2ab35741ca14070ee7a3adc9caa1a33b3a0d8dff06a4261154812c77da7ac585'
def req(ok,msg):
 if not ok:raise RuntimeError(msg)
def sha(p):
 with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def read(p):return json.loads(p.read_bytes())
def module(name,p,h):
 req(p.resolve()==p and sha(p)==h,'exact source module changed');s=importlib.util.spec_from_file_location(name,p);m=importlib.util.module_from_spec(s);s.loader.exec_module(m);return m

def plan(a):
 req(not STAGE.exists() and not RESULT.exists() and shutil.disk_usage(R).free>31*1024**3,'fresh private D stage and reserve');m=module('MediumNative',SCRIPT,a.script_sha);old=module('Worker',OLD_DRIVER,OLD_SHA);native,cpu,w,rootuv,base,r,f,ref,b,attrs,prior,specs=m.bind(a.plan,a.plan_sha);doc=read(a.plan)
 for row in prior['files']:req(sha(m.PARENT/row['package'])==row['sha256'],'original exact package')
 req(len(prior['files'])==10,'ten exact original native source packages')
 return m,old,prior['files'],dict(status='READ_ONLY_EXACT_MEDIUM_SWARD_NATIVE_PLAN',source_plan_sha256=a.plan_sha,script_sha256=a.script_sha,source_report_sha256=doc['report_sha256'],stage=str(STAGE),original_packages=prior['files'],parts=[{k:s[k] for k in ('package','stats','source_vertices','bounds_min_cm','bounds_max_cm','native_static_radius_m','native_clearance_radius_m','max_actual_bottom_offset_m','root_denominator')} for s in specs],native_launched=False,actual_native_render=False,release_eligible=False)

def prepare(m,rows):
 req(STAGE.resolve()==STAGE and STAGE.parent==R and not STAGE.exists(),'new exact stage');STAGE.mkdir();d=read(m.PARENT/'UnwrittenLands.uproject');req('Modules' not in d and any(x['Name']=='GeometryScripting' and x['Enabled'] for x in d['Plugins']),'actual code-free GeometryScript descriptor');d['Description']='Private two genuine medium sward root-source meshes; author/fresh only';(STAGE/'UnwrittenLands.uproject').write_text(json.dumps(d,indent=2));(STAGE/'Config').mkdir();(STAGE/'Saved').mkdir();shutil.copyfile(m.PARENT/'Config/DefaultEngine.ini',STAGE/'Config/DefaultEngine.ini')
 for row in rows:
  src=m.PARENT/row['package'];dst=STAGE/row['package'];req(src.resolve()==src and dst.resolve()==dst and not dst.exists() and sha(src)==row['sha256'],'exact known additive local source');dst.parent.mkdir(parents=True,exist_ok=True)
  with src.open('rb') as i,dst.open('xb') as o:shutil.copyfileobj(i,o,1024*1024)
  req(sha(dst)==row['sha256'],'exact copied source')

def phase(P,old,a,mode):
 # Wait only for already retired own shader/engine helpers; never stop foreign.
 deadline=time.monotonic()+60
 while True:
  try:old.check(P);break
  except RuntimeError:
   if time.monotonic()>deadline:raise
   time.sleep(2)
 log=E/f'studio-medium-sward-native-{mode}.log';out=E/f'studio-medium-sward-native-{mode}.process.log';sig=E/f'studio-medium-sward-native-{mode}.yield';req(not any(q.exists() for q in (log,out,sig)),'fresh stage evidence');args=[P.UE/'Engine/Binaries/Win64/UnrealEditor-Cmd.exe',STAGE/'UnwrittenLands.uproject',f'-ExecutePythonScript={SCRIPT}','-RenderOffscreen','-NoSound','-d3d12','-unattended','-nop4','-nosplash','-NoAutoRecompile','-NoLiveCoding',f'-abslog={log}',f'-ZenDataPath={P.D_ENV["UE-ZenDataPath"]}',f'-LocalDataCachePath={P.D_ENV["UE-LocalDataCachePath"]}'];env={**os.environ,'UNWRITTEN_MEDIUM_PROJECT':str(STAGE),'UNWRITTEN_MEDIUM_MODE':mode,'UNWRITTEN_MEDIUM_PLAN':str(a.plan),'UNWRITTEN_MEDIUM_PLAN_SHA':a.plan_sha,'UNWRITTEN_MEDIUM_YIELD':str(sig),'PYTHONDONTWRITEBYTECODE':'1'}
 import psutil
 start=time.monotonic()
 with out.open('xb') as stream:
  child=P.start_phase(args,stream,env=env);at=None
  try:
   while child.poll() is None:
    try:child.wait(timeout=5)
    except subprocess.TimeoutExpired:
     P.preflight()
     if (P.playing() or (R/'gaming-mode.gate').exists() or time.monotonic()-start>1200) and at is None:sig.touch(exist_ok=False);at=time.monotonic()
     if at is not None and time.monotonic()-at>120:raise RuntimeError('native own yield deadline')
  finally:
   if child.poll() is None:
    owner=psutil.Process(child.pid);children=owner.children(recursive=True)
    for p in [*reversed(children),owner]:
     try:p.terminate()
     except psutil.NoSuchProcess:pass
    _,alive=psutil.wait_procs([*children,owner],timeout=5)
    for p in alive:
     try:p.kill()
     except psutil.NoSuchProcess:pass
    child.wait(timeout=20)
 raw=log.read_text(errors='replace');token='STUDIO_MEDIUM_SWARD_AUTHOR COMPLETE parts=2' if mode=='author' else 'STUDIO_MEDIUM_SWARD_FRESH VERIFIED parts=2';return dict(exit=child.returncode,seconds=time.monotonic()-start,log_sha256=sha(log)),child.returncode==0 and not sig.exists() and token in raw and raw.count('STUDIO_MEDIUM_SWARD_PART ')==2 and 'Traceback (most recent call last)' not in raw and 'Fatal error' not in raw

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--plan',type=Path,required=True);p.add_argument('--plan-sha',required=True);p.add_argument('--script-sha',required=True);p.add_argument('--owner-native-medium-sward-reviewed',action='store_true');a=p.parse_args();sys.dont_write_bytecode=True;req(all(re.fullmatch('[a-f0-9]{64}',x) for x in (a.plan_sha,a.script_sha)),'reviewed exact source pins');m,old,rows,summary=plan(a)
 if not a.owner_native_medium_sward_reviewed:print(json.dumps(summary));return
 os.environ['UNWRITTEN_D_BUILD']='1';os.environ['PYTHONDONTWRITEBYTECODE']='1';sys.path.insert(0,str(R/'StudioProfessionalIntegration/Tools'));import Package as P
 req(P.D_ONLY and P.ROOT==R,'D-only reviewed serial worker');result={**summary,'status':'BLOCKED_PRIVATE_DERIVATIVE_QUARANTINED'}
 def retention():return dict(ids=sorted(P.Retention.inventory(R)),latest=sha(P.LATEST),preview=sha(R/'lantern-preview.json'))
 with P.lock('worker'):
  before=retention()
  try:
   old.check(P);_,_,_,again=plan(a);req(again==summary,'exact source unchanged');prepare(m,rows);result.update(status='RUNNING',native_launched=True);P.write(RESULT,result)
   result['author'],ok=phase(P,old,a,'author');P.write(RESULT,result);req(ok,'actual native author failed');ar=STAGE/'Saved/MediumSwardAuthor.json';q=read(ar);req(q['status']=='NATIVE_MEDIUM_SWARD_AUTHORED_PENDING_FRESH' and q['plan_sha256']==a.plan_sha and len(q['proof'])==2 and len(q['files'])==13 and all(x in q['files'] for x in rows),'actual native additive mesh/material source');result['author_receipt_sha256']=sha(ar);P.write(RESULT,result)
   result['fresh'],ok=phase(P,old,a,'fresh');P.write(RESULT,result);req(ok,'actual independent native fresh incomplete');fr=STAGE/'Saved/MediumSwardFresh.json';f=read(fr);req(f['status']=='FRESH_NATIVE_MEDIUM_SWARD_SOURCE_VERIFIED_PENDING_TERRAIN_RENDER_MOTION' and f['author_sha256']==sha(ar) and f['proof']==q['proof'] and f['files']==q['files'] and f['graph']==q['graph'] and not f['actual_native_render'],'actual independent exact native graph/geometry source');expected={str(x['package']) for x in q['files'] if x not in rows};req(expected=={'Content/'+m.MAT.removeprefix('/Game/')+'.uasset',*('Content/'+x['package'].split('.')[0].removeprefix('/Game/')+'.uasset' for x in q['proof'])},'exact two meshes and one material only');req(all(sha(STAGE/x['package'])==x['sha256'] for x in f['files']) and all(sha(m.PARENT/x['package'])==x['sha256'] for x in rows),'actual source/native bytes unchanged');result.update(status=f['status'],fresh_receipt_sha256=sha(fr),files=f['files'],actual_proof=f['proof'],actual_graph=f['graph'],runtime_qualified=False,actual_runtime_cpu_render_buffer='NOT_RUN',actual_optical_motion='NOT_RUN')
  except BaseException as exc:result.update(status='BLOCKED_PRIVATE_DERIVATIVE_QUARANTINED',error=repr(exc));raise
  finally:result.update(retention_before=before,retention_after=retention());P.write(RESULT,result);req(before==result['retention_after'],'owner retention changed')
if __name__=='__main__':main()
