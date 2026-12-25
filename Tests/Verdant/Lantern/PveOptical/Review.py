"""Actual PVE one-specimen raster/wood qualification. No native launch or promotion.
"""
import argparse,hashlib,json,math,re,sys
from pathlib import Path
import numpy as np
from PIL import Image
sys.path.insert(0,str(Path(__file__).resolve().parent.parent))
from WindRenderedRigid import transform_fit,residuals
# Reuse the exact established reversible subpixel matcher, but use native
# actual image dimensions rather than the old square Hornbeam ROI bounds.
import importlib.util
sp=importlib.util.spec_from_file_location('PriorWoodReview',Path(__file__).resolve().parent.parent/'HornbeamClose/Review.py');old=importlib.util.module_from_spec(sp);sp.loader.exec_module(old)
RECEIPT='182167a776f302225c1b54afe1f00ad80069a3afc6de2a830c15ff200aefa79f'
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def require(ok,msg):
    if not ok:raise ValueError(msg)
def rows(raw,tag):return [dict(re.findall(r'(\w+)=([^\s]+)',line)) for line in raw.splitlines() if tag+' ' in line]
def track(a,b,box):
    x0,y0,x1,y1=map(int,box);h,w=a.shape;require(20<=x0<x1<=w-20 and 20<=y0<y1<=h-20 and x1-x0>=38 and y1-y0>=38,'Invalid manually reviewed wood ROI')
    kept=[];total=0
    for y in range(y0+9,y1-9,16):
        for x in range(x0+9,x1-9,16):
            total+=1;q=old.local_match(a,b,x,y)
            if q is None:continue
            dx,dy,c=q;tx,ty=int(round(x+dx)),int(round(y+dy));rev=old.local_match(b,a,tx,ty)
            if rev is not None and math.hypot(tx+rev[0]-x,ty+rev[1]-y)<=.75:kept.append((x,y,dx,dy,c))
    return kept,total
def motion(a,b,boxes):
    tracks={k:track(a,b,v) for k,v in boxes.items()}
    if any(len(v[0])<8 or len(v[0])<.25*v[1] for v in tracks.values()):return {'status':'INSUFFICIENT_WOOD_TEXTURE','matches':{k:[len(v[0]),v[1]] for k,v in tracks.items()}}
    points={k:np.asarray(v[0],float) for k,v in tracks.items()};anchor=points['anchor'] if 'anchor' in points else points['root'];global_fit=transform_fit(np.vstack(list(points.values())));local_fit=transform_fit(anchor)
    return {'status':'MEASURED','regions':{k:{'matches':len(v),'median_px':float(np.median(np.linalg.norm(v[:,2:4],axis=1))),'global_p90':float(np.percentile(residuals(v,global_fit),90)),'anchor_p90':float(np.percentile(residuals(v,local_fit),90))} for k,v in points.items()}}
def actual_sm6(raw):
    # Forced argument alone does not prove hardware use. Accept the actual
    # selected format as emitted by this installed game/editor build.
    return ('RHI D3D12 with Feature Level SM6 is supported and will be used.' in raw
            and 'Creating D3D12 RHI with Max Feature Level SM6' in raw
            and 'rhifeaturelevel="SM6"' in raw and 'shaderplatform="PCD3D_SM6"' in raw)
def bound_provenance(raw):
    observed=rows(raw,'PVE_OPTICAL_BOUND_SOURCE');require(len(observed)==3 and {x['kind'] for x in observed}=={'imported','nanite','extended'},'Exact actual imported/built/extended bounds')
    ext,=rows(raw,'PVE_OPTICAL_BOUND_EXTENSION');require(ext['assembly']=='1','Actual Nanite assembly bound owner')
    def vec(x):
        a=tuple(map(float,x.split(',')));require(len(a)==3 and all(map(math.isfinite,a)),'Finite exact bounds');return np.asarray(a)
    values={x['kind']:(vec(x['min']),vec(x['max'])) for x in observed}
    i0,i1=values['imported'];n0,n1=values['nanite'];e0,e1=values['extended'];negative=vec(ext['negative']);positive=vec(ext['positive'])
    require(all(np.all(hi>lo) for lo,hi in values.values()),'Positive actual boxes')
    same=lambda a,b,tol:np.all(np.abs(a-b)<=tol)
    require(same(i1+positive-i0+negative,[800.173920,774.424530,1139.044506],.2) and abs(i0[2]-negative[2]+1.769482)<=.2,'Exact prior unloaded/imported-extended box')
    require(same(e1-e0,[949.954224,894.614136,1216.997925],.2) and abs(e0[2]+1.769531)<=.2,'Exact prior post-cache assembly box')
    require(same(n0-negative,e0,.01) and same(n1+positive,e1,.01),'Exact installed UE Nanite+extension equation')
    require(abs(n0[2]+1.769482)<=.2,'Actual geometry root seating not culling extension')
    return {'native_unextended_height_cm':float(n1[2]-n0[2]),'actual_sources':observed,'actual_extension':ext}
def inspect(folder,log,metadata,annotation=None):
    folder,log,metadata=map(Path,(folder,log,metadata));require(sha(metadata)==RECEIPT,'Exact prior genuine native asset metadata changed');meta=json.loads(metadata.read_bytes());raw=log.read_text(errors='replace')
    require(actual_sm6(raw) and 'LogExit: Exiting.' in raw and not re.search(r'Fatal error|Ensure condition failed|Failed to compile Material|DXGI_ERROR_DEVICE_(?:HUNG|REMOVED)',raw),'Real SM6 clean actual viewport required')
    bounds=bound_provenance(raw);g,=rows(raw,'PVE_OPTICAL_GRAPH');require(g['source']==meta['asset'] and g['bones']=='1564' and g['branch_parents']=='401' and g['groups']=='3' and g['distinct_subtrees']=='1' and g['native_scale']=='1' and abs(float(g['height_cm'])-bounds['native_unextended_height_cm'])<=.01 and abs(float(g['root_cm']))<=.01,'Actual exact source native scale/branch roster')
    branches=rows(raw,'PVE_OPTICAL_BRANCH');require(len(branches)==2 and len({v['base'] for v in branches})==2 and len({v['tip'] for v in branches})==2,'Distinct actual branch parents required')
    for v in branches:require(v['parent_group']==g['trunk_group'] and v['tip_group']!=g['trunk_group'] and v['actual_reference_hierarchy']=='1' and float(v['reach_cm'])>=65 and float(v['length_m'])>.08 and 0<=float(v['leaf_area'])<.8*float(v['physical_area']),'Actual woody branch ancestry/source area invalid')
    require([(v['base'],v['tip']) for v in branches]==[(g['a_base'],g['a_tip']),(g['b_base'],g['b_tip'])],'Actual chosen branch identity changed')
    proxy,=rows(raw,'PVE_OPTICAL_PROXY');require(all(proxy[k]=='1' for k in ('native_nanite','voxel','assemblies','actual_gpu_provider','instance_count','root_seated')) and proxy['mode']=='0' and proxy['poses']=='8','Actual GPU-only native provider/instance missing')
    require([x['path'] for x in rows(raw,'PVE_OPTICAL_MATERIAL')]==[x['instance'] for x in meta['materials']],'Actual original source material slots changed')
    end,=rows(raw,'PVE_OPTICAL_END');require(end['code']=='0' and end['release']=='0' and end['prior_mode']==end['restored_mode'],'Actual valid terminal and mode restore')
    winds=rows(raw,'PVE_OPTICAL_WIND');frames=rows(raw,'PVE_OPTICAL_FRAME');marks=rows(raw,'PVE_OPTICAL_MARK');ready=rows(raw,'PVE_OPTICAL_READY');images=rows(raw,'PVE_OPTICAL_IMAGE');require(len(winds)==12 and len(frames)==len(ready)==len(images)==36,'Exact actual 3-view 4-arm 3-frame witness missing');capture={};source_marks={}
    for view in range(3):
        fixed=None;positions=None
        for arm in range(4):
            w,=[x for x in winds if (int(x['view']),int(x['arm']))==(view,arm)];speed=math.sqrt(10.) if arm%2 else 0.;require(abs(float(w['actual_submitted_speed'])-speed)<1.e-5 and w['requested_world_mps']==('3.000000,1.000000' if arm%2 else '0.000000,0.000000') and float(w['amplitude'])==arm%2,'Actual wind submitted to real subsystem')
            for sample in range(3):
                k=(view,arm,sample);pick=lambda x:tuple(map(int,(x['view'],x['arm'],x['sample'])))==k;f,=filter(pick,frames);r,=filter(pick,ready);im,=filter(pick,images);m={int(x['marker']):[float(x['x_px']),float(x['y_px'])] for x in marks if pick(x)}
                require(f['size']=='2560,1600' and f['normal_shadows']=='1' and r['shaders']==r['assets']=='0' and int(r['textures'])>0 and int(r['resident_clusters'])>=min(int(r['total_clusters']),max(32,int(r['root_pages'])*16)) and abs(float(r['blended_amplitude'])-arm%2)<=.05 and r['settled']=='1','Actual resident/shader/wind readiness')
                require(int(im['completion_frame'])>int(f['frame']) and int(im['max'])-int(im['min'])>20 and int(im['visible'])>40960,'Actual completed nonblank raster missing')
                ident=(f['eye'],f['aim'],f['fov']);require(fixed is None or fixed==ident,'Actual fixed camera changed');fixed=ident
                expected=set(range(6)) if view==0 else {2,3} if view==1 else {4,5};require(set(m)==expected and (positions is None or all(math.dist(m[i],positions[i])<=.02 for i in expected)),'Actual native reference marker stability');positions=m;source_marks[view]=m
                file=folder/f'view{view}-arm{arm}-frame{sample}.png';with_image=Image.open(file);require(with_image.size==(2560,1600),'Actual raster dimensions');with_image.verify();with_image.close();capture[k]={'file':file.name,'sha256':sha(file),'frame':f,'readiness':r}
    out={'status':'ACTUAL_PVE_RASTERS_PENDING_WOOD_VISUAL_REVIEW','actual_source':g,'actual_bounds_provenance':bounds,'actual_woody_branch_ancestry':branches,'actual_gpu_provider':proxy,'native_log_sha256':sha(log),'actual_captures':list(capture.values()),'actual_reference_markers':source_marks,'branch_motion_qualified':False,'release_eligible':False,'publication_authority':False}
    if annotation is None:return out
    require(annotation['wood_only_manual_review'] is True and set(annotation['views'])=={'0','1','2'},'All actual root/trunk/independent woody branches must be manually reviewed');results={};passed=[]
    for view in range(3):
        ann=annotation['views'][str(view)];require(ann['reference_sha256']==capture[(view,0,0)]['sha256'],'Exact actual manually reviewed image hash');boxes=ann['boxes'];names={'root':0,'trunk':1} if view==0 else {'anchor':2,'tip':3} if view==1 else {'anchor':4,'tip':5};require(set(boxes)==set(names),'Actual wood groups required')
        vv=list(boxes.values());require(vv[0][2]<=vv[1][0] or vv[1][2]<=vv[0][0] or vv[0][3]<=vv[1][1] or vv[1][3]<=vv[0][1],'Independent ROI overlap')
        for name,i in names.items():
            x,y=source_marks[view][i];box=boxes[name];require(math.hypot(max(0,box[0]-x,x-box[2]),max(0,box[1]-y,y-box[3]))<=100,'Manually reviewed wood not near native reference marker')
        arms=[]
        for arm in range(4):
            arr=[]
            for sample in range(3):
                with Image.open(folder/capture[(view,arm,sample)]['file']) as z:arr.append(np.asarray(z.convert('L'),dtype=np.float64))
            arms.append([motion(a,b,boxes) for a,b in zip(arr,arr[1:])])
        ok=all(v['status']=='MEASURED' for a in arms for v in a)
        if ok:
            for calm,breeze in ((arms[0],arms[1]),(arms[2],arms[3])):
                if view==0:ok=ok and all(max(v['regions'][k]['median_px'] for v in breeze)<=max(1.,max(v['regions'][k]['median_px'] for v in calm)+.5) for k in boxes)
                else:ok=ok and all(max(v['regions']['tip'][metric] for v in breeze)>max(1.25,max(v['regions']['tip'][metric] for v in calm)+.5) for metric in ('global_p90','anchor_p90')) and max(v['regions']['anchor']['anchor_p90'] for v in breeze)<=1.
        results[str(view)]={'arms':arms,'motion_gate':ok};passed.append(ok)
    out.update(status='ACTUAL_PVE_WOOD_MOTION_PENDING_VISUAL_REVIEW' if all(passed) else 'ACTUAL_PVE_WOOD_MOTION_HELD',branch_motion_qualified=all(passed),wood_motion=results);return out
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('folder');p.add_argument('log');p.add_argument('metadata');p.add_argument('output',type=Path);p.add_argument('--annotation',type=Path);a=p.parse_args();require(not a.output.exists(),'Fresh result only');a.output.write_text(json.dumps(inspect(a.folder,a.log,a.metadata,json.loads(a.annotation.read_bytes()) if a.annotation else None),indent=2),encoding='utf8')
