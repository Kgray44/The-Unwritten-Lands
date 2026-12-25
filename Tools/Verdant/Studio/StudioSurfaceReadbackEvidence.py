"""Strict offline evidence reader for private real Studio surface readback.

Caller seals native source/DLL/copy/receipt, process exit and screenshot paths.
This reader cannot assert pixel/material association from placed component slots;
manual actual GBuffer ROI correspondence is required. Black SSS is a measurement,
not pass/fail proof of leaf transmission. No game or native launch.
"""
import math,re,hashlib
from pathlib import Path
TARGETS=('Lit','BaseColor','Roughness','WorldNormal','ShadingModel','SubsurfaceColor')
SHOTS=(('Forest','Wide'),('Forest','Ground'),('Bank','Wide'),('Bank','Ground'))

def req(ok,message):
    if not ok:raise ValueError(message)
def rows(raw,label):
    line=re.compile(r'\b'+re.escape(label)+r' (.+)$')
    for row in raw.splitlines():
        hit=line.search(row)
        if not hit:continue
        values=dict(re.findall(r'([a-zA-Z_0-9]+)=([^ ]+)',hit.group(1)))
        req(values,'malformed '+label);yield values

def one(seq,message):
    result=list(seq);req(len(result)==1,message);return result[0]
def vector(s):
    a=tuple(float(x) for x in s.split(','));req(len(a)==3 and all(math.isfinite(x) for x in a),'actual finite vector');return a
def close(a,b,tol):return len(a)==len(b) and max(abs(x-y) for x,y in zip(a,b))<=tol

def aim(rotation):
    pitch,yaw,_=map(math.radians,rotation);return math.cos(pitch)*math.cos(yaw),math.cos(pitch)*math.sin(yaw),math.sin(pitch)

def shot_proof(raw,scene,shot,target,ev):
    req(target in TARGETS and math.isfinite(ev),'invalid requested buffer or EV')
    q=one((x for x in rows(raw,'STUDIO_MATERIAL_SHOT') if x['scene']==scene and x['shot']==shot),'unique actual screenshot command')
    debug=target!='Lit';frame=int(q['frame']);eye=vector(q['eye']);rot=vector(q['rotation']);pawn=vector(q['pawn_local_cm']);fov=float(q['fov']);req(0<fov<180,'invalid FOV')
    req(q['buffer']==target and int(q['visual'])==int(debug),'actual viewport buffer mismatch')
    render=[x for x in rows(raw,'STUDIO_MATERIAL_RENDER_FAMILY') if abs(int(x['frame'])-frame)<=12 and x['fixed']=='1' and abs(float(x['ev'])-ev)<=.0001 and int(x['visual'])==int(debug) and (x['buffer']==target if debug else x['buffer']=='None') and close(vector(x['eye']),eye,2.) and close(vector(x['aim']),aim(rot),.01)]
    req(render,'actual frame-local render family buffer/pose/EV missing')
    ready=[x for x in rows(raw,'STUDIO_CAPTURE_READY') if x['stage']==scene+shot and abs(int(x['frame'])-frame)<=24 and all(x[k]=='0' for k in ('shaders','assets','compiling')) and int(x['streak'])>=8]
    req(ready,'actual settled capture readiness missing')
    season=one((x for x in rows(raw,'STUDIO_SURFACE_SEASON') if x['scene']==scene and x['shot']==shot),'actual MegaPlant world collection readback missing')
    req(season['collection']=='/Game/Megaplant_Library/RuntimeMaterials/SampleAssets/Materials/MaterialFunctions/MPC_GlobalFoliageActor.MPC_GlobalFoliageActor' and season['read_only']=='1','wrong world collection/read-only state')
    values={k:float(season[k]) for k in ('default_health','default_season','live_health','live_season')};req(all(math.isfinite(v) for v in values.values()),'actual finite health/season readback')
    slot=[x for x in rows(raw,'STUDIO_SURFACE_SLOT') if x['scene']==scene and x['shot']==shot]
    summary=one((x for x in rows(raw,'STUDIO_SURFACE_SLOT_SUMMARY') if x['scene']==scene and x['shot']==shot),'unique actual resident slot summary')
    req(int(summary['actual_registered'])>0 and int(summary['unique_bindings'])==len(slot)>0,'actual resident slot counts')
    ids={(x['source'],x['slot'],x['effective']) for x in slot};req(len(ids)==len(slot),'duplicate actual bindings')
    for x in slot:
        req(all(x[k].startswith('/Game/') for k in ('source','source_material','effective','master')) and all(x[k] in ('0','1') for k in ('same_source','two_sided','default_lit','foliage')) and int(x['slot'])>=0 and int(x['blend'])>=0,'actual typed native binding incomplete')
        req((x['source_material']==x['effective'])==(x['same_source']=='1'),'source/effective material mismatch')
    return {'scene':scene,'shot':shot,'target':target,'frame':frame,'eye':eye,'rotation':rot,'pawn':pawn,'fov':fov,'render_frames':[int(x['frame']) for x in render],'actual_bindings':slot,'actual_megaplant_season':values,'registered_batches':int(summary['actual_registered'])}

def inspect(raw,profile,target,ev,expected_build):
    from PIL import Image
    req(expected_build in raw and 'STUDIO_COVERAGE FAIL' not in raw and not re.search(r'Fatal error|DXGI_ERROR_DEVICE_(?:HUNG|REMOVED)|GPU Crashed',raw,re.I),'actual native source/failure')
    req('RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0 safe=0' in raw,'actual selected HWGI/VSM not proved')
    results={}
    for scene,shot in SHOTS:
        key=scene+shot;r=shot_proof(raw,scene,shot,target,ev);p=Path(profile)/'Saved/Screenshots'/f'StudioCoverage{key}-Readback-{target}.png';req(p.is_file(),'actual image missing: '+key)
        with Image.open(p) as im:
            req(im.format=='PNG' and im.size==(1280,720),'actual exact image dimensions/format');im.load();ext=im.convert('RGB').getextrema();r['channel_extrema']=ext
        if target=='Lit':req(any(maximum>0 for _,maximum in ext),'actual Lit is black')
        r.update(image_sha256=hashlib.sha256(p.read_bytes()).hexdigest(),image=str(p));results[key]=r
    req(len({r['image_sha256'] for r in results.values()})==4 or target=='SubsurfaceColor','duplicate actual images')
    return {'target':target,'ev':ev,'shots':results,'release_eligible':False,'pixel_material_association':False}

def compare(control,trial):
    req(control['target']=='Lit' and trial['target'] in TARGETS and control['ev']==trial['ev'],'actual paired targets/EV')
    for key,a in control['shots'].items():
        b=trial['shots'][key];req(close(a['eye'],b['eye'],2.) and close(a['rotation'],b['rotation'],.05) and close(a['pawn'],b['pawn'],2.) and abs(a['fov']-b['fov'])<=.01,'actual camera pose mismatch '+key)
        req(a['actual_megaplant_season']==b['actual_megaplant_season'],'actual health/season changed '+key)
        # Registered slot inventories may vary with streaming; don't infer exact
        # pixels from these rows. Compare effective materials for common bindings.
        k=lambda x:(x['source'],x['slot']);aa={k(x):x for x in a['actual_bindings']};bb={k(x):x for x in b['actual_bindings']};req(aa.keys()&bb.keys(),'actual common mesh slots missing')
        for x in aa.keys()&bb.keys():req(aa[x]==bb[x] or all(aa[x][f]==bb[x][f] for f in ('source_material','effective','master','blend','two_sided','default_lit','foliage','same_source')),'actual common slot material mismatch')
    return {'status':'MATCHED_NATIVE_BUFFER_PENDING_PIXEL_ROI_REVIEW','release_eligible':False}
