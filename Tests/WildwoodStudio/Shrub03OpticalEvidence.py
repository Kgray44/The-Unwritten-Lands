import hashlib,math,re,struct
from PIL import Image
from pathlib import Path
PHASES=('CalmA','BreezeA','CalmB','BreezeB')
def require(b,m):
    if not b:raise ValueError(m)
def dicts(raw,key):
    return [dict(re.findall(r'(\w+)=([^\s]+)',x)) for x in re.findall(re.escape(key)+r' ([^\r\n]+)',raw)]
def xy(v):return tuple(float(x) for x in v.split(','))
def inspect(raw,profile,variant,expected_buffer=None,opposite=False):
    """Actual raster workflow only. Independent human/optical analysis remains required."""
    require(variant in range(4) and 'STUDIO_SHRUB_OPTICAL_FAIL' not in raw and 'STUDIO_COVERAGE FAIL' not in raw,'actual native fail')
    require(expected_buffer in (None,'Lit','BaseColor'),'admitted diagnostic buffer')
    camera=dicts(raw,'STUDIO_SHRUB_OPTICAL_CAMERA')
    # Historical immutable pre-selector logs remain readable, but a new run
    # cannot masquerade as Lit if the caller omitted the expected selector.
    mode=expected_buffer or 'Lit';new_capture=bool(camera) or expected_buffer is not None
    if new_capture:
        require(len(camera)==1 and int(camera[0]['variant'])==variant and camera[0]['opposite']==str(int(opposite)) and camera[0]['fov']=='65' and all(len(xy(camera[0][k]))==3 and all(math.isfinite(x) for x in xy(camera[0][k])) for k in ('eye_cm','aim','pawn_cm')),'actual exact camera readback')
    target=dicts(raw,'STUDIO_SHRUB_OPTICAL_TARGET')
    require(len(target)==1 and int(target[0]['variant'])==variant,'one actual exact target')
    t=target[0];label='abcd'[variant];name='SM_shrub_03_'+label
    require(t['mesh']=='/Game/Foundry/StudioBankBotanyCC0/shrub_03/StaticMeshes/'+name+'.'+name and t['material']=='/Game/Foundry/StudioBankBotanyCC0/shrub_03/Materials/M_shrub_03_RootWind.M_shrub_03_RootWind','exact native shape/material')
    require(all(t[k]==v for k,v in {'dry':'1','basal_support':'6','ring_support':'8','no_collision_nav':'1','source_projection':'1','optical_motion':'0'}.items()),'actual dry exact registered support')
    points=[xy(t[k]) for k in ('root_px','stem_px','upper0_px','upper1_px')]
    require(all(len(p)==2 and all(math.isfinite(z) for z in p) and 96<=p[0]<=2464 and 96<=p[1]<=1504 for p in points),'actual native projected points')
    require(math.dist(points[1],points[2])>=64 and math.dist(points[1],points[3])>=64 and math.dist(points[2],points[3])>=20,'actual visibly separated source anchors')
    collision=dicts(raw,'STUDIO_SHRUB_OPTICAL_COLLISION')
    require(collision and all(int(r['variant'])==variant and r['before']==r['after'] and r['specimen_hits']=='0' and r['query_equal']=='1' and r['no_physics']=='1' and r['no_navigation']=='1' for r in collision),'actual overlap before/after query equality')
    frames=dicts(raw,'STUDIO_SHRUB_OPTICAL_FRAME');commits=dicts(raw,'STUDIO_SHRUB_OPTICAL_FRAME_COMMITTED')
    keys=[(p,str(i)) for p in PHASES for i in range(3)]
    require([(r['phase'],r['sample']) for r in frames]==keys and [(r['phase'],r['sample']) for r in commits]==keys,'actual 12 ordered captures')
    images=[];prev=0;light=None
    for f,c in zip(frames,commits):
        require(int(f['variant'])==int(c['variant'])==variant and c['actual_owner_held']=='1' and f['fov']=='65','actual same native source and owner')
        if new_capture or 'buffer' in f or 'buffer' in c:require(new_capture and f.get('buffer')==c.get('buffer')==mode,'actual requested and committed readback buffer')
        expect=(4.,0.) if f['phase'].startswith('Breeze') else (0.,0.)
        require(all(math.dist(xy(r[k]),expect)<=.031 for r in (f,c) for k in ('wind_mps','mpc_mps')),'actual owner/MPC wind readback')
        require(int(f['frame'])==int(c['request_frame']) and prev<int(c['request_frame'])<int(c['complete_frame']),'actual committed frame ordering')
        prev=int(c['complete_frame']);require(light is None or light==f['light'],'fixed light receipt drift');light=f['light']
        path=Path(profile)/'Saved/Screenshots'/f"StudioShrub{variant}{f['phase']}{f['sample']}.png";b=path.read_bytes()
        require(len(b)==int(c['bytes']) and len(b)>8192 and b[:8]==b'\x89PNG\r\n\x1a\n' and b[12:16]==b'IHDR' and struct.unpack('>II',b[16:24])==(2560,1600),'actual committed PNG size/resolution')
        with Image.open(path) as image:image.verify()
        images.append({'phase':f['phase'],'sample':int(f['sample']),'sha256':hashlib.sha256(b).hexdigest(),'file':str(path)})
    require(len({x['sha256'] for x in images})==12,'distinct actual sampled rasters')
    done=dicts(raw,'STUDIO_SHRUB_OPTICAL_CAPTURE PASS')
    require(len(done)==1 and int(done[0]['variant'])==variant and all(done[0][k]==v for k,v in {'arms':'4','samples':'3','committed':'12','restored':'1','component_retired':'1','persistent_write':'0','optical_motion':'0','release':'0'}.items()),'actual component and owner restoration')
    if new_capture or 'buffer' in done[0]:require(new_capture and done[0].get('buffer')==mode,'actual terminal diagnostic buffer')
    return {'buffer':mode if new_capture else 'historical-Lit','camera':camera[0] if camera else None,'light':light,'variant':variant,'target':t,'images':images,'actual_native_raster_workflow':True,'optical_motion_proven':False,'release_eligible':False}

def matched_view(a,b):
    """A diagnostic pair must have the actual same source target and real seat.
    Return false rather than infer equal cameras from the command line.
    Opposite-bearing runs are independent new views, not matched to standard.
    """
    if a.get('buffer')!='Lit' or b.get('buffer')!='BaseColor' or a.get('variant')!=b.get('variant') or not a.get('camera') or not b.get('camera') or not a.get('light') or a['light']!=b.get('light'):return False
    x,y=a['target'],b['target'];ca,cb=a['camera'],b['camera']
    return (x['mesh']==y['mesh'] and x['material']==y['material'] and x['cpd']==y['cpd'] and ca['opposite']==cb['opposite'] and
            all(math.dist(xy(x[k]),xy(y[k]))<=.001 for k in ('root_m','seat_m')) and
            all(math.dist(xy(x[k]),xy(y[k]))<=1.0 for k in ('root_px','stem_px','upper0_px','upper1_px')) and
            math.dist(xy(ca['eye_cm']),xy(cb['eye_cm']))<=.25 and math.dist(xy(ca['pawn_cm']),xy(cb['pawn_cm']))<=.25 and
            math.dist(xy(ca['aim']),xy(cb['aim']))<=.025 and ca['fov']==cb['fov']=='65')
