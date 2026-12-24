"""Real fixed-camera calm/breeze witnesses for exact private living ground."""
from pathlib import Path
import re,math
import AspenTrialWind as A
import WindRendered as W
import WindRenderedRigid as R
import WindPyramid as Pyramid
import FernFrondWitness as Fern
from WindSpecies import visual_bounds
from YoungAdoption import residual_roster
SOURCES={
 'grass_medium_01_large_a_LOD0':'MI_LivingGrass',
 'fern_02_a':'MI_LivingFern',
 'dandelion_01_a_LOD0':'MI_LivingFlower',
}
def names():return A.names()+list(SOURCES)
def route():return A.route(names())
def mixed_roster(text):
    rows=re.findall(r'LANTERN_MIXED_MATURE form=(\d+) native_source=(\S+) count=(\d+)',text)
    broad=conifer=0;variants=set()
    for form,path,count in rows:
        n=int(count);assert n>0
        if '/Tree_European_Aspen/' in path:broad+=n;variants.add(path)
        elif '/Tree_Norway_Spruce/' in path:conifer+=n
        else:raise ValueError('Unexpected mature visual source')
    total=broad+conifer
    assert total>1000 and len(variants)>=2 and min(broad,conifer)>=.25*total,"Mixed mature forest coverage failed"
    return {'broadleaf':broad,'conifer':conifer,'broadleaf_variants':len(variants),'broadleaf_fraction':broad/total}
def paired_context(text,rows,proj,wind):
    """Every specimen, including native trees, needs an exact paired view.

    Weather, camera isolation and restoration are measured separately from
    optical motion. Reject unrelated frames even if they look animated.
    """
    n=len(rows)
    weather=re.findall(r'LANTERN_WIND state=(\w+) speed=([.\d]+) amplitude=([.\d]+) camera=([-.,\d]+)',text)
    visible=re.findall(r'LANTERN_WIND_CAMERA_VISIBILITY pawn_hidden=(\d+) attached=(\d+) newly_hidden=(\d+) sightline=(\d+)',text)
    restored=re.findall(r'LANTERN_WIND_CAMERA_RESTORE restored=(\d+) remaining=(\d+)',text)
    assert len(visible)==len(restored)==n and len(weather)==len(proj)==len(wind)==2*n
    assert 'LANTERN_ROUTE command=LanternLeave ok=1' in text
    assert not re.search(r'LANTERN_ROUTE command=\S+ ok=0|Fatal error|Ensure condition failed|LANDSCAPE stock fallback|WILDWOOD_REGROWTH fallback',text)
    def close(x,y,tol):
        a=list(map(float,x.split(',')));b=list(map(float,y.split(',')))
        return len(a)==len(b) and all(math.isfinite(u) and math.isfinite(v) and abs(u-v)<tol for u,v in zip(a,b))
    for i,row in enumerate(rows):
        a,b=proj[2*i:2*i+2];c,d=weather[2*i:2*i+2];e,f=wind[2*i:2*i+2]
        assert a[0]==b[0]==row[0] and a[1]==c[0]==e[0]=='calm' and b[1]==d[0]==f[0]=='breeze'
        assert a[6]==b[6]=='1600,900' and close(a[8],b[8],.01)
        assert all(close(a[j],b[j],.1) for j in (2,3,4,5)) and close(a[7],b[7],.05) and close(c[3],d[3],.05)
        assert float(c[1])<.01 and float(d[1])>5. and float(c[2])<.01 and float(d[2])>.1
        assert math.hypot(*map(float,e[1:]))<.01 and math.hypot(*map(float,f[1:]))>5.
        assert visible[i][0]=='1' and visible[i][3]=='3' and restored[i][0]==visible[i][2] and restored[i][1]=='0'
    return True


def measured_status(result):
    """Separate the completion of capture from the passing of motion/lighting.

    Even qualified numeric evidence still requires human visual review.
    """
    if len(result.get('lighting',[]))!=4 or not result.get('matched'):return 'FAIL'
    if any(row.get('status')!='PASS' for row in result['lighting']):return 'FAIL'
    wind=result.get('wind') or {}
    if wind.get('status')!='MEASURED':return 'FAIL'
    if not wind.get('all_motion_observed') or not wind.get('sampled_skeletal_motion_observed'):return 'FAIL'
    young=wind.get('young_roster')
    if not young:return 'FAIL'
    if young.get('residual_motion_required'):
        residual=result.get('residual_wind') or {}
        if residual.get('status')!='PASS' or residual.get('roster')!=young or not result.get('identity') or residual.get('identity')!=result['identity'] or residual.get('source')!=result.get('source'):return 'FAIL'
    elif not wind.get('all_tree_motion_observed'):return 'FAIL'
    if not result.get('shadow_regressions') or any(result['shadow_regressions'].values()):return 'FAIL'
    return 'MEASURED_PENDING_VISUAL_REVIEW'


def ground_return(text):
    first=re.findall(r"LANTERN_GROUND_ANCHOR state=record xyz=([-.,\d]+)",text)
    last=re.findall(r"LANTERN_GROUND_ANCHOR state=return xyz=([-.,\d]+) delta_cm=([.\d]+)",text)
    assert len(first)==len(last)==1,"Missing unique actual Ground anchor teleport"
    a,b=[tuple(map(float,x.split(","))) for x in (first[0],last[0][0])]
    assert len(a)==len(b)==3 and all(math.isfinite(x) for x in (*a,*b))
    assert float(last[0][1])<=.05 and math.dist(a,b)<=.05
    return {"first":a,"return":b,"delta_cm":float(last[0][1]),"same_world_anchor":True}

def framed_contacts(text,rows,*,shadow_isolated=True):
    """Require paired actual source pose, complete frame and shadow isolation.
    Contact points are native LOD vertices close to actual ground, not a
    lower plant band that can move normally above the rooted stem.
    """
    frame=re.findall(r"LANTERN_WIND_FRAME_BOUNDS asset=(\S+) state=(\w+) box=([-.,\d]+) full=(\d+)",text)
    contact=re.findall(r"LANTERN_WIND_CONTACT_POINTS asset=(\S+) state=(\w+) points=(\S+)",text)
    label="LANTERN_WIND_SHADOW_ISOLATION" if shadow_isolated else "LANTERN_WIND_NORMAL_CONTEXT"
    isolation=re.findall(label+r" asset=(\S+) state=(\w+) dynamic=(\d+) same_source_pose=(\d+)",text)
    restored=re.findall(r"LANTERN_WIND_SHADOW_RESTORE dynamic=(\d+)",text)
    assert len(frame)==len(contact)==len(isolation)==2*len(rows)
    assert (len(restored)==len(rows) and all(x=="1" for x in restored)) if shadow_isolated else not restored
    result={}
    for i,row in enumerate(rows):
        fs=frame[2*i:2*i+2];cs=contact[2*i:2*i+2];ss=isolation[2*i:2*i+2]
        for j,state in enumerate(("calm","breeze")):
            assert fs[j][:2]==cs[j][:2]==ss[j][:2]==(row[0],state) and fs[j][3]=="1" and ss[j][2:]==(("0" if shadow_isolated else "1"),"1")
            x1,y1,x2,y2=map(float,fs[j][2].split(","))
            assert 24<=x1<x2<=1576 and 24<=y1<y2<=876
        assert all(abs(float(a)-float(b))<=.1 for a,b in zip(fs[0][2].split(","),fs[1][2].split(",")))
        assert cs[0][2]==cs[1][2],"Same actual source contact pixels expected"
        points=[] if cs[0][2]=="none" else [tuple(map(float,x.split(","))) for x in cs[0][2].split(";")]
        assert all(len(p)==2 and 24<=p[0]<=1576 and 24<=p[1]<=876 for p in points)
        result[row[0]]=points
    return result

def contact_patch_motion(first,second,points):
    """Never accept an absent contact correspondence as zero movement."""
    a,b=W.gray(first),W.gray(second)
    unique=[]
    for p in points:
        x,y=map(round,p)
        if all(math.hypot(x-u,y-v)>14 for u,v in unique):unique.append((x,y))
    matches=[]
    for x,y in unique:
        # Native projected actual contact vertex, not an arbitrary textured
        # moving lower leaf. Small root neighborhood only.
        region=(x-8,y-8,x+9,y+9)
        candidates=W.patch_motion(a,b,region,step=24,radius=7,patch=15)
        if candidates:
            nearest=min(candidates,key=lambda c:math.hypot(c[0]-x,c[1]-y))
            if math.hypot(nearest[0]-x,nearest[1]-y)<=3:matches.append(nearest)
    return W.summarize(matches)

def ground_witness(text,images,*,pose_witness=True):
    rows=re.findall(r'LANTERN_WIND_SPECIES asset=(\S+) material=(\S+) pipeline=(\S+) root=([-.,\d]+) height_cm=([.\d]+) camera=([-.,\d]+) rotation=([-.,\d]+)',text)
    wind=re.findall(r'LANTERN_LIVING_WIND_FIELD state=(\w+) x=([-\.\d]+) y=([-\.\d]+)',text)
    proj=re.findall(r'LANTERN_WIND_PROJECT asset=(\S+) state=(\w+) root=([-.,\d]+) top=([-.,\d]+) left=([-.,\d]+) right=([-.,\d]+) viewport=(\d+,\d+) camera=([-.,\d]+) fov=([.\d]+)',text)
    assert len(rows)==len(names()) and len(wind)==len(proj)==2*len(rows) and len(images)==6*len(rows)
    assert [r[0].split('.')[-1] for r in rows]==names()
    assert paired_context(text,rows,proj,wind)
    contacts=framed_contacts(text,rows) if pose_witness else {}
    result=[];trees=[]
    tree_rows=[r for r in rows if r[0].split(".")[-1] not in SOURCES]
    native_tree_data=A.native_data(text,tree_rows)
    bounds=visual_bounds(text,rows,required=True)
    for i,row in enumerate(rows):
        asset=row[0];name=asset.split('.')[-1]
        a,b=proj[2*i:2*i+2]
        frames=images[i*6:i*6+6]
        if name not in SOURCES:
            assert row[2]=='actual_gpu_dynamic_wind'
            crops=R.projected_bands(a)
            quiet=[Pyramid.pair(x,y,crops) for x,y in zip(frames[:3],frames[1:3])]
            gust=[Pyramid.pair(x,y,crops) for x,y in zip(frames[3:],frames[4:])]
            trees.append({'asset':asset,'status':'VISUAL_OCCLUSION_UNRESOLVED' if bounds[i]['blocked'] else R.verdict(quiet,gust)})
            continue
        assert row[2]=='actual_living_ground_wpo' and '/LivingGround/'+SOURCES[name] in row[1]
        assert f'LANTERN_LIVING_WIND_PROXY asset={asset} actual_wpo=1 material_wpo=1' in text
        calm,breeze=wind[2*i:2*i+2];a,b=proj[2*i:2*i+2]
        assert calm[0]=='calm' and breeze[0]=='breeze' and math.hypot(*map(float,calm[1:]))<.01 and math.hypot(*map(float,breeze[1:]))>5.
        assert a[0]==b[0]==asset and a[1]=='calm' and b[1]=='breeze' # matched within native precision above
        if name=="fern_02_a":
            geometry=Fern.projection(text,asset,contacts.get(asset) if pose_witness else None)
            measured=Fern.measure(frames,geometry)
            # The historical 333 ground/crown box must not be promoted by
            # the morphology-specific route. No actual visible root/leaf
            # correspondence means unqualified, independent of shader WPO.
            observed=bool(pose_witness and not bounds[i]["blocked"] and measured["observed"])
            result.append({"asset":asset,"native_material":row[1],"calm_crown_px":measured["calm"],"breeze_crown_px":measured["breeze"],
                "breeze_root_px":measured["root"],"root_measurement":measured["root_status"],"frond_measurement":measured["frond_status"],
                "contact_points":len(contacts.get(asset,[])),"frond_points":len(geometry["fronds"]) if geometry else 0,
                "source_lod_triangles":geometry["source_triangles"] if geometry else 0,"measurement_pairs":measured["pairs"],"observed":observed,
                "caution":"Real source LOD surface and scene-color support; source visibility is conservative and image patches still require human visual review. Not GPU vertex deformation proof."})
            continue
        # Existing source-specific fixed camera and optical witness, not
        # arbitrary full-frame movement from weather or moving sunlight.
        crops=W.native_regions(a)
        frames=images[i*6:i*6+6]
        quiet=[W.inspect(x,y,crops) for x,y in zip(frames[:3],frames[1:3])]
        gust=[W.inspect(x,y,crops) for x,y in zip(frames[3:],frames[4:])]
        def peak(xs,keys):
            return max((z[k].get('p90_motion_px',0) for z in xs for k in keys if z[k].get('status')=='MEASURED'),default=0.)
        crowns=('crown_left','crown_right')
        calm_px=peak(quiet,crowns);gust_px=peak(gust,crowns);root_px=peak(gust,('root',))
        root_status="LEGACY_LOWER_PLANT_BAND"
        if pose_witness:
            root_pairs=[contact_patch_motion(x,y,contacts[asset]) for x,y in zip(frames[3:],frames[4:])]
            calm_root_pairs=[contact_patch_motion(x,y,contacts[asset]) for x,y in zip(frames[:3],frames[1:3])]
            valid=all(x["status"]=="MEASURED" for x in root_pairs+calm_root_pairs)
            root_status="ACTUAL_CONTACT_PATCHES" if valid else "UNMEASURED_CONTACT_TEXTURE"
            root_px=max((x.get("p90_motion_px",0.) for x in root_pairs),default=0.) if valid else None
        observed=gust_px>=1.2 and gust_px>=2*calm_px+.4 and root_px is not None and root_px<=max(1.,.45*gust_px)
        result.append({'asset':asset,'native_material':row[1],'calm_crown_px':calm_px,'breeze_crown_px':gust_px,'breeze_root_px':root_px,'root_measurement':root_status,'contact_points':len(contacts.get(asset,[])),'observed':observed,
                       'caution':'Rendered motion evidence only; actual contact-point image patches remain subject to visibility review. Source vertex projection is not GPU displacement proof.'})
    assert len(result)==len(SOURCES)
    # Capture eight skeletal specimens is not evidence for the static
    # residual young library. Account for the actual visible source roster;
    # require its own native differential-motion receipts before qualification.
    visit=text.split("LANTERN_ROUTE command=LanternTwin ok=1",1)
    young=residual_roster(visit[-1],aspen_trial=True)
    skeletal=all(t['status']=='DIFFERENTIAL_CROWN_MOTION_OBSERVED' for t in trees)
    return {'young_roster':young,'sampled_skeletal_motion_observed':skeletal,'mixed':mixed_roster(text),'visual_bounds':bounds,'paired_context_verified':True,'ground':result,'trees':trees,'native_tree_data':native_tree_data,'all_tree_motion_observed':skeletal and not young['residual_motion_required'],'all_motion_observed':all(x['observed'] for x in result),'visual_review_required':True,'publication_authority':False}


def matching_normal_companion(isolated_text,normal_text,normal_images,expected_names):
    """Normal gameplay shadows are intact. No numeric root/crown promotion
    from these potentially shadow-confounded images; pair the exact same
    source and camera as the isolated motion measurement for visual review.
    """
    ray=r"LANTERN_WIND_SPECIES asset=(\S+) material=(\S+) pipeline=(\S+) root=([-.,\d]+) height_cm=([.\d]+) camera=([-.,\d]+) rotation=([-.,\d]+)"
    proj=r"LANTERN_WIND_PROJECT asset=(\S+) state=(\w+) root=([-.,\d]+) top=([-.,\d]+) left=([-.,\d]+) right=([-.,\d]+) viewport=(\d+,\d+) camera=([-.,\d]+) fov=([.\d]+)"
    views=re.findall(ray,isolated_text);normal=re.findall(ray,normal_text)
    assert [v[0].split(".")[-1] for v in views]==list(expected_names) and len(normal_images)==6*len(views)
    assert views==normal,"Normal companion source/material/camera mismatch"
    p0,p1=re.findall(proj,isolated_text),re.findall(proj,normal_text)
    assert p0==p1,"Exact normal/isolated native source projection mismatch"
    isolated_contacts=framed_contacts(isolated_text,views,shadow_isolated=True)
    normal_contacts=framed_contacts(normal_text,normal,shadow_isolated=False)
    assert isolated_contacts==normal_contacts
    # The normal companion must retain the same actual fern source surface
    # positions. It does not need to qualify motion under dynamic shadows.
    for asset,*_ in views:
        if asset.split(".")[-1]=="fern_02_a":
            assert Fern.projection(isolated_text,asset,isolated_contacts[asset])==Fern.projection(normal_text,asset,normal_contacts[asset])
    def context(t):
        return re.findall(r"LANTERN_WIND state=(\w+) speed=([.\d]+) amplitude=([.\d]+) camera=([-.,\d]+)",t)
    # Exact comparable native wind field and actual camera; not a mere
    # screenshot count. Restore state remains mandatory on each route.
    a,b=context(isolated_text),context(normal_text)
    assert len(a)==len(b)==2*len(views) and all(x[0]==y[0] and abs(float(x[1])-float(y[1]))<=.01 and abs(float(x[2])-float(y[2]))<=.01 and x[3]==y[3] for x,y in zip(a,b))
    assert all("LANTERN_ROUTE command=LanternLeave ok=1" in t for t in (isolated_text,normal_text))
    return {"same_sources":len(views),"same_camera_projection":True,"normal_dynamic_shadows":True,
            "normal_visual_review_required":True,"release_eligible":False}
