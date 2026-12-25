"""Exact private fern-only whole-world/motion proof; no optical identity or release claim."""
import hashlib,math,re
from pathlib import Path
from PIL import Image
FERN_ID='3a15379f686eec2d'
ORIGINAL='/Game/Foundry/RuntimeFoliage/LivingGround/MI_Living'
POSITIVE='/Game/Foundry/StudioSSSCleanGraph/M_FernPositive.M_FernPositive'
ARMS=('CalmA','BreezeA','CalmB','BreezeB')
def mat(arm,grass=False):
    assert arm in ('FernReference','FernPositive')
    if arm=='FernPositive' and not grass:return POSITIVE
    role='Grass' if grass else 'Fern';return ORIGINAL+role+'.MI_Living'+role
def records(raw,marker):
    return [dict(re.findall(r'([a-z_0-9]+)=([^ ]+)',l.strip())) for l in raw.splitlines() if marker+' ' in l]
def sha(p):
    with p.open('rb') as f:return hashlib.file_digest(f,'sha256').hexdigest()
def vec(s):return tuple(map(float,s.split(',')))
def near(a,b,tol):return len(a)==len(b) and math.dist(a,b)<=tol

def inspect_tiles(raw,arm):
    assert 'STUDIO_FERN_TRANSMISSION_TILE_FAIL' not in raw
    tiles={};visits=0
    for x in records(raw,'STUDIO_FERN_TRANSMISSION_TILE'):
        assert x['arm']==arm and x['fern_material']==mat(arm) and x['grass_material']==mat(arm,True)
        assert x['actual_registered']==x['rooted_wpo']=='1' and re.fullmatch('[0-9a-f]{16}',x['ids']) and re.fullmatch('[0-9a-f]{8}',x['pose'])
        counts=(int(x['fern']),int(x['grass']));assert min(counts)>=0
        key=x['tile'];assert re.fullmatch(r'-?\d+,-?\d+',key)
        value={'fern':counts[0],'grass':counts[1],'ids':x['ids'],'pose':x['pose']}
        if key in tiles:assert tiles[key]==value,'Same returned tile identity changed'
        tiles[key]=value;visits+=1
    assert tiles and any(x['fern']>0 for x in tiles.values()) and any(x['grass']>0 for x in tiles.values())
    return {'tiles':tiles,'visits':visits,'unique_tiles':len(tiles),'fern':sum(x['fern'] for x in tiles.values()),'grass':sum(x['grass'] for x in tiles.values())}

def compare_tiles(ref,pos):
    common=set(ref['tiles'])&set(pos['tiles']);assert common
    unmatched=sorted(set(ref['tiles'])^set(pos['tiles']))
    assert all(ref['tiles'][k]==pos['tiles'][k] for k in common),'Material trial changed physical placement identity'
    return {'common_tiles':len(common),'unmatched_tiles':unmatched,'common_fern':sum(ref['tiles'][k]['fern'] for k in common),'common_grass':sum(ref['tiles'][k]['grass'] for k in common),'physical_identity_measured':True,'whole_world_render_qualification':False}

def validate_motion_buffer_frame(shot,done,buffer,byte_count,families):
    assert buffer in ('BaseColor','ShadingModel') and done['visual']=='1' and done['selector']==buffer
    request=int(shot['frame']);complete=int(done['complete_frame'])
    assert int(done['request_frame'])==request and complete>=request+4 and int(done['bytes'])==byte_count>0
    eye=vec(shot['eye_cm']);pitch,yaw,_=map(math.radians,vec(shot['rotation']));aim=(math.cos(pitch)*math.cos(yaw),math.cos(pitch)*math.sin(yaw),math.sin(pitch))
    assert any(request<=int(x['frame'])<=complete and x['visual']=='1' and x['buffer']==buffer and x['fixed']=='1' and abs(float(x['ev'])+4.614979)<.0001 and near(vec(x['eye']),eye,2.) and near(vec(x['aim']),aim,.01) for x in families),'No actual shadow-independent renderer family during capture ownership'


def inspect_motion(raw,profile,arm,buffer=None):
    assert buffer in (None,'BaseColor','ShadingModel')
    if buffer:assert raw.count(f'STUDIO_FERN_SHADOW_MOTION PASS buffer={buffer} targets=1 arms=4 samples=3 matched_camera=1 matched_light=1 optical_motion=0 release=0')==1
    else:assert 'STUDIO_FERN_SHADOW_MOTION PASS' not in raw
    assert raw.count('STUDIO_FERN_TRANSMISSION_MOTION PASS targets=1 arms=4 samples=3 matched_camera=1 matched_light=1 optical_motion=0 release=0')==1 and 'LogExit: Exiting.' in raw
    assert 'STUDIO_GROUND_MACRO_CAPTURE FAIL' not in raw and 'STUDIO_GROUND_MACRO_FOOT target=' not in raw
    owner=records(raw,'STUDIO_GROUND_MOTION_ARM');assert len(owner)==4
    for x,phase in zip(owner,ARMS):
        expected=(0.,0.) if phase.startswith('Calm') else (6.,2.);assert x['target']=='ForestFern' and x['phase']==phase and vec(x['requested'])==vec(x['actual_base'])==expected
    restored=records(raw,'STUDIO_GROUND_MOTION_RESTORE');assert len(restored)==1 and all(vec(x['original'])==vec(restored[0]['wind']) for x in owner)
    fov=records(raw,'STUDIO_GROUND_MOTION_FOV');fov_restore=records(raw,'STUDIO_GROUND_MOTION_FOV_RESTORE');assert len(fov)==len(fov_restore)==1 and fov[0]['original']==fov_restore[0]['option'] and fov[0]['requested']=='65' and fov[0]['persistent_write']==fov_restore[0]['persistent_write']=='0'
    seat=records(raw,'STUDIO_GROUND_MACRO_SEAT');assert len(seat)==1 and seat[0]['target']=='ForestFern' and seat[0]['id']==FERN_ID and near(vec(seat[0]['root_xy_m']),(-57.1282,-103.5597),.0001) and 1.55<=math.dist(vec(seat[0]['seat_xy_m']),vec(seat[0]['root_xy_m']))<=2.15
    tex=records(raw,'STUDIO_GROUND_MACRO_TEXTURES');assert len(tex)==1 and tex[0]['material']==mat(arm) and tex[0]['exact_sources']==tex[0]['full_2k']=='3' and tex[0]['resident']=='1'
    slots=records(raw,'STUDIO_GROUND_TRANSMISSION_SLOT');assert len(slots)==13
    for x in slots:assert x['scene']=='ForestFern' and x['id']==FERN_ID and x['slot']=='0' and x['effective']==mat(arm) and '/Scans/Fern/fern_02_2k/' in x['source'] and x['rooted']==x['wpo']==x['two_sided']==x['foliage']=='1'
    render=records(raw,'STUDIO_SSS_CONTROL_RENDER');assert len(render)==13
    for x in render:assert x['target']=='ForestFern' and x['id']==FERN_ID and x['arm']==arm and all(x[k]=='1' for k in ('rt','rt_enable','lumen_hw','gi','vsm','volumetric','fog'))
    proxy_fields=('asset_nanite','proxy_nanite','disallow_nanite','force_disable_nanite','effective_nanite_override','source_nanite_override');proxy={tuple(x[k] for k in proxy_fields) for x in render};assert len(proxy)==1
    keys=[(p,i) for p in ARMS for i in range(3)];sets=[]
    for marker in ('STUDIO_GROUND_MACRO_SHOT','STUDIO_GROUND_MACRO_FRAMING','STUDIO_GROUND_MOTION_LIGHT','STUDIO_FERN_TRANSMISSION_MOTION_COMPLETE','STUDIO_FERN_TRANSMISSION_MOTION_BOX'):
        rows=records(raw,marker);assert len(rows)==12;group={(x['phase'],int(x['seq'])):x for x in rows};assert list(group)==keys and all(x['target']=='ForestFern' for x in rows);sets.append(group)
    shots,framing,light,complete,boxes=sets;frames=[];first=None
    transport=records(raw,'STUDIO_TRANSPORT_FAMILY')
    buffer_families=records(raw,'STUDIO_MATERIAL_RENDER_FAMILY')
    buffer_complete=records(raw,'STUDIO_FERN_MOTION_BUFFER_COMPLETE')
    buffer_completions={(x['phase'],int(x['seq'])):x for x in buffer_complete}
    assert (len(buffer_complete)==12 and list(buffer_completions)==keys) if buffer else not buffer_complete
    for key in keys:
        x=shots[key];f=framing[key];l=light[key];c=complete[key];phase,i=key
        assert x['id']==c['id']==FERN_ID and x['role']=='4' and x['grounded']==x['crouch']==f['first_person']==f['near_nonblocking_corridor']==c['actual_view']=='1'
        assert int(x['frame'])==int(c['request_frame'])<int(c['complete_frame']) and (not frames or int(x['frame'])>frames[-1]['frame'])
        assert any(abs(int(v['frame'])-int(x['frame']))<=24 and v['mode']=='baseline' and v['fixed']=='1' and abs(float(v['fixed_ev'])+4.614979)<.0001 and (buffer or all(v[k]=='1' for k in ('direct','gi','lumen_diffuse','sky','fog'))) for v in transport),'Actual fixed-EV renderer family missing'
        assert near(vec(x['wind_mps']),(0,0) if phase.startswith('Calm') else (6,2),.03) and 0<=float(x['gust'])<=1.000001 and (not phase.startswith('Calm') or abs(float(x['gust']))<=.000001)
        box=vec(boxes[key]['projected_box']);assert boxes[key]['id']==FERN_ID and boxes[key]['optical_identity']=='0' and len(box)==4 and 0<=box[0]<box[2]<2560 and 0<=box[1]<box[3]<1600
        eye=vec(x['eye_cm']);rot=vec(x['rotation']);root=vec(f['root_pixel']);upper=vec(f['upper_pixel']);light_values=vec(l['actual']);assert len(light_values)==13 and math.dist(root,upper)>=64 and abs(float(x['fov'])-65)<.05
        if first is None:first=(eye,rot,root,upper,light_values,box)
        assert all(near(a,b,t) for a,b,t in zip((eye,rot,root,upper),first,(.251,.026,.4,.4))) and near(box,first[5],2.5)
        assert all(abs(a-b)<=((t*max(1,abs(b))) if z in (3,5) else t)+1e-7 for z,(a,b,t) in enumerate(zip(light_values,first[4],(.02,.02,.02,.002,.1,.002,.00001,.1,.0001,.0001,.0001,.001,0.))))
        p=Path(profile)/'Saved/Screenshots'/f'StudioGroundMacroForestFern{phase}{i}.png';assert p.is_file() and p.stat().st_size==int(c['bytes'])
        with Image.open(p) as im:
            assert im.size==(2560,1600) and any(hi>lo for lo,hi in im.convert('RGB').getextrema())
            if buffer=='ShadingModel':
                import numpy as np
                pixels=np.asarray(im.convert('RGB').crop(tuple(map(int,box))))
                mask=np.all(pixels==(123,123,230),axis=2);ground=np.all(pixels==(89,255,89),axis=2)
                assert mask.sum()>100 and ground.sum()>100,'Actual projected foliage/ground shading classes missing'
        if buffer:
            bm=buffer_completions[key];assert bm['target']=='ForestFern' and bm['id']==FERN_ID and bm['request_frame']==c['request_frame'] and bm['complete_frame']==c['complete_frame']
            validate_motion_buffer_frame(x,bm,buffer,p.stat().st_size,buffer_families)
        frames.append({'phase':phase,'seq':i,'frame':int(x['frame']),'complete_frame':int(c['complete_frame']),'path':str(p),'sha256':sha(p),'root_px':root,'upper_px':upper,'projected_box':box,'eye_cm':eye,'rotation':rot,'light':light_values,'gust':float(x['gust'])})
    gust_adequate=all(max(x['gust'] for x in frames if x['phase']==p)>=.2 for p in ('BreezeA','BreezeB'))
    result={'status':'ACTUAL_FERN_MOTION_PENDING_OPTICAL_REVIEW','arm':arm,'source_material':mat(arm),'frames':frames,'proxy':dict(zip(proxy_fields,next(iter(proxy)))),'actual_gust_adequate':gust_adequate,'root_fixed_projection_only':True,'optical_motion_qualified':False,'release_eligible':False}
    if buffer:result.update(buffer=buffer,actual_shadow_independent_renderer_verified=True)
    return result
