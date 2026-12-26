"""Owner-coordinated editor build/play proof of the *independent* Studio copy.

Never runs on import or changes the normal package registry. Full native work
requires the global worker lease, real owner idle state, and exact copy receipt.
"""
from __future__ import annotations
import argparse,hashlib,json,math,os,re,struct,subprocess as sp,time,sys
from pathlib import Path
import psutil
from StudioProject import ROOT,REPO,PROJECT_ROOT,regular,git,sha,source_identity

IMAGES=("StudioBeforeSelection","StudioConfirm","StudioArrivalCold","StudioArrival","StudioWalked",
        "StudioLeaveConfirm","StudioReturnConfirm","StudioReenteredCold","StudioReentered")

def inspect_adaptive(data,visits):
    worlds=re.findall(r"STUDIO_WORLD ready=1 version=2 seed=([a-f0-9]+) digest=([a-f0-9]+) mesh_vertices=(\d+) triangles=(\d+) water_triangles=(\d+)",data)
    plans=re.findall(r"STUDIO_ADAPTIVE_TERRAIN coarse=(\d+) half=(\d+) quarter=(\d+) vertices=(\d+) triangles=(\d+) budget=(\d+) fine_relief_m=([.\d]+)",data)
    traces=re.findall(r"STUDIO_ADAPTIVE_COLLISION samples=(\d+) seams=(\d+) max_delta_cm=([.\d]+) min_normal_dot=([.\d]+)",data)
    if len(worlds)!=visits or len(plans)!=visits or len(traces)!=visits or len(set(worlds))!=1 or len(set(plans))!=1:
        raise RuntimeError("Exact adaptive world identity and physical proof missing")
    for world,plan,trace in zip(worlds,plans,traces):
        coarse,half,quarter,vertices,faces,budget=map(int,plan[:6]); n,seams=map(int,trace[:2])
        if world[0]!="57494c44574f4f44" or int(world[4])<=0 or coarse+half+quarter!=512*512 or min(coarse,half,quarter)<=0 or budget!=1500000 or not 524288<faces<=budget or vertices!=int(world[2]) or faces!=int(world[3]) or float(plan[6])<=0 or n<36 or seams<=0 or float(trace[2])>1.5 or float(trace[3])<.95:
            raise RuntimeError("Adaptive topology, budget or real collision readback invalid")
    return worlds,{"plans":plans,"collision_traces":traces}
def inspect_scenic(data,visits,ground_trial=False,ground_ecology=False):
    if ground_ecology and not ground_trial:raise ValueError('EcologyV2 requires the explicit private ground trial')
    plans=re.findall(r"STUDIO_ARRIVAL_PLAN scenic=(\d+) xy_m=([^ ]+) height_m=([^ ]+) heading=([^ ]+) mature_near=(\d+) mature_ahead=(\d+) rooted_ahead=(\d+) species_ahead=(\d+) score=([^\r\n]+)",data)
    mode="private_ecology_v2_trial admitted=1 actual=MI_WildwoodStudioGroundEcologyV2" if ground_ecology else "private_height_blend_trial admitted=1 actual=MI_WildwoodStudioGround" if ground_trial else "exact_reference admitted=1 actual=MI_wjvpaff"
    colors="ecological=1 neutral_reference=0" if ground_trial else "ecological=0 neutral_reference=1"
    if len(plans)!=visits or len(set(plans))!=1 or any(p[0]!="1" or int(p[4])<5 or int(p[5])<5 or int(p[6])<6 or int(p[7])!=2 for p in plans):
        raise RuntimeError("Actual safe mixed-forest scenic arrival plan missing")
    if len(re.findall(r"STUDIO_GROUND mode="+re.escape(mode)+r" uv_tile_cm=",data))!=visits or data.count("STUDIO_GROUND_VERTEX_COLOR "+colors)!=visits:
        raise RuntimeError("Exact intended ground material and vertex-color mode absent")
    return {"plan":plans[0],"ground_profile":"ecology_v2" if ground_ecology else "height_blend" if ground_trial else "exact_reference","geometry_parity_independent_of_material":True}
def nanite_residency(data,stages):
    result={}
    for stage in stages:
        rows=re.findall(r"STUDIO_NANITE_RESIDENCY stage="+stage+r" game_frame=(\d+) render_frame=(\d+) sources=(\d+) manager_ready=(\d+) quality=([.\d]+) max_streaming_pages=(\d+) max_root_pages=(\d+) wind_mode=(-?\d+)",data)
        if len(rows)!=1:raise RuntimeError("Actual render-thread Nanite residency missing: "+stage)
        game,render,count,ready,quality,max_pages,max_root,mode=rows[0]
        sources=re.findall(r"STUDIO_NANITE_SOURCE stage="+stage+r" path=(\S+) batches=(\d+) instances=(\d+) resource_id=(\d+) root_pages=(\d+) all_pages=(\d+) resident_clusters=(\d+) total_clusters=(\d+) voxel_materials=([a-fA-F0-9]+)",data)
        if int(count)<=0 or ready!="1" or mode!="0" or len(sources)!=int(count) or len({r[0] for r in sources})!=len(sources):raise RuntimeError("Actual native tree residency/motion owner unavailable: "+stage)
        if any(int(r[1])<=0 or int(r[2])<=0 or int(r[4])<=0 or int(r[5])<int(r[4]) or int(r[7])<=0 or int(r[6])>int(r[7]) for r in sources):raise RuntimeError("Invalid actual Nanite resource counters")
        result[stage]={"game_frame":int(game),"render_frame":int(render),"quality":float(quality),"max_streaming_pages":int(max_pages),"max_root_pages":int(max_root),"actual_sources":sources,"wind_mode":int(mode)}
    return result
def ecology_v2_texture_sources():
    def obj(path):return path+"."+path.rsplit("/",1)[-1]
    root="/Game/Foundry/"
    mapping={}
    for layer,relative,base,normal,orh in (
        ("Soil","Scans/Floor/wjvpaff_tier_1/Textures/","T_wjvpaff_4K_B","T_wjvpaff_4K_N","T_WildwoodLantern_ORH"),
        ("Rock","Scans/Cliff/xibjbg3_tier_1/Textures/","T_xibjbg3_4K_B","T_xibjbg3_4K_N","T_WildwoodLantern_CliffORH")):
        for channel,name in zip(("Base","Normal","ORH"),(base,normal,orh)):
            mapping[layer+channel]=(obj(root+relative+name),4096)
    for layer,source in (("MossLitter","Moss"),("Leaf","Leaf"),("Needle","Needle")):
        for channel in ("Base","Normal","ORH"):
            mapping[layer+channel]=(obj(root+"OrganicStudy/T_Lh"+source+channel),2048)
    for channel in ("Base","Normal","ORH"):
        mapping["GreenMoss"+channel]=(obj(root+"StudioTerrain/EcologyV2/T_Moss001"+channel),2048)
    return mapping

def ground_texture_readback(data,stages,ground_trial,ground_ecology=False):
    if ground_ecology and not ground_trial:raise ValueError('EcologyV2 requires the explicit private ground trial')
    result={};expected={layer+channel for layer in ('Soil','Rock','Moss','Leaf','Needle') for channel in ('Base','Normal','ORH')} if ground_trial else {'BaseColorTexture','NormalTexture','MetallicRoughnessTexture','OcclusionTexture'}
    sources=ecology_v2_texture_sources() if ground_ecology else {}
    if ground_ecology:expected=set(sources)
    for stage in stages:
        rows=re.findall(r'STUDIO_GROUND_TEXTURE scene='+stage+r' parameter=(\S+) (.+)',data)
        summaries=re.findall(r'STUDIO_GROUND_TEXTURES scene='+stage+r' trial=(\d) bindings=(\d+) source_exact=(\d+) non_default=(\d+) resident=(\d+) unexpected_virtual=(\d) ready=(\d)',data)
        if len(rows)!=len(expected) or {r[0] for r in rows}!=expected or len(summaries)!=1:raise RuntimeError('Exact actual ground texture parameter readback missing: '+stage)
        mode,bindings,source,nondefault,resident,virtual,ready=map(int,summaries[0])
        if mode!=int(ground_trial) or bindings!=len(expected):raise RuntimeError('Ground texture readback wrong actual profile')
        if 'Cold' not in stage and (source!=bindings or nondefault!=bindings or resident!=bindings or virtual or not ready or any('bound=1' not in r[1] or 'source_exact=1' not in r[1] or 'default=0' not in r[1] or 'resource=1' not in r[1] for r in rows)):
            raise RuntimeError('Settled ground texture actual imported/resource/readback unresolved: '+stage)
        if ground_ecology and "Cold" not in stage:
            for parameter,line in rows:
                asset,size=sources[parameter]
                if not re.search(r"(?:^| )asset="+re.escape(asset)+r"(?: |$)",line) or not re.search(r"(?:^| )source="+str(size)+"x"+str(size)+r"(?: |$)",line):
                    raise RuntimeError("Actual EcologyV2 bound scan path/size mismatch: "+stage+" "+parameter)
        result[stage]={"parameters":rows,"summary":summaries[0]}
    return result

def validate_distinct_route_images(images,curtain_review,ready):
    groups={}
    for name,row in images.items():groups.setdefault(row["sha256"],set()).add(name)
    duplicates=[names for names in groups.values() if len(names)>1]
    # Both cold captures show the same fully opaque player loading card,
    # which can be byte identical at the same genuine phase. All seven
    # scene/menu captures must remain distinct, including both settled worlds.
    # Actual two separate curtain transition/readiness receipts are mandatory.
    proper_curtains=(curtain_review and len(ready)==2 and
                     int(ready[0][1])<int(ready[1][0]))
    if duplicates and not (proper_curtains and duplicates==[{"StudioArrivalCold","StudioReenteredCold"}]):
        raise RuntimeError("Duplicate native frames")
    return bool(duplicates)

def inspect(log,profile,commit,attempt,exit_code,ground_trial=False,curtain_review=False,production=False,spatial_layers=False,geology_layers=False):
    if exit_code!=0:raise RuntimeError("Actual Studio game exit failed")
    data=log.read_text(encoding="utf8",errors="replace")
    stamps=re.findall(r"GENESIS_BUILD ([^\r\n]*)",data)
    if stamps!=[f"Studio {attempt} revision={commit[:8]}"]:raise RuntimeError("Actual executable source stamp mismatch")
    if "LogExit: Exiting." not in data or re.search(r"STUDIO_(?:REVIEW FAIL|WORLD refused|ART failed)|Fatal error|Ensure condition|Failed to compile Material",data):
        raise RuntimeError("Studio actual route failed or lacks terminal log")
    if curtain_review:
        ready=re.findall(r"STUDIO_CURTAIN_READY resident_frame=(\d+) frame=(\d+) near=(\d+) canopy=(\d+) native_sources=(\d+) native_ready=(\d+) ground_ready=1 streak=(\d+) seconds=([.\d]+)",data)
        if data.count("STUDIO_CURTAIN started frame=")!=2 or data.count("STUDIO_CURTAIN_RELEASED frame=")!=2 or len(ready)!=2 or any(int(row[1])-int(row[0])<180 or int(row[4])<=0 or int(row[4])!=int(row[5]) or int(row[6])<2 for row in ready):
            raise RuntimeError("Actual player curtain did not witness both settled native releases")
    else:ready=[]
    worlds,adaptive=inspect_adaptive(data,2)
    scenic=inspect_scenic(data,2,ground_trial)
    rendered=re.findall(r"STUDIO_RENDER_SETTLED phase=(\d+) cold_frame=(\d+) resident_frame=(\d+) frame=(\d+) (.+)",data)
    if [r[0] for r in rendered]!=["1","3"] or any(int(r[2])<int(r[1]) or int(r[3])-int(r[2])<180 for r in rendered):raise RuntimeError("Actual cold and settled forest frame proof absent")
    stages=("ArrivalCold","ArrivalSettled","ReentryCold","ReentrySettled")
    residency=nanite_residency(data,stages)
    textures=ground_texture_readback(data,stages,ground_trial)
    if data.count("STUDIO_WIND_MODE acquired previous=")!=2 or data.count("STUDIO_WIND_MODE released prior=")!=2:raise RuntimeError("Real Studio wind mode lease/release not witnessed")
    wind=re.findall(r"STUDIO_WIND_OWNER phase=(\d+) actual_subsystem=1 amplitude=([.\d]+) wind_mps=([.\d]+)",data)
    if [phase for phase,amp,speed in wind]!=["1","3"] or any(not math.isfinite(float(amp)) or not math.isfinite(float(speed)) or float(amp)<0 or (float(speed)>.05 and float(amp)<=0) for phase,amp,speed in wind):
        raise RuntimeError("Native wind provider must resolve after rendering each real visit")
    walks=re.findall(r"STUDIO_REVIEW walked_cm=([\d.]+)",data)
    if len(walks)!=1 or float(walks[0])<200 or data.count("STUDIO_REVIEW_LOCAL PASS menu_travel=1 real_walk=1 no_saves=1 return=1 reentry=1")!=1:
        raise RuntimeError("Actual walking and return verification absent")
    if f"STUDIO_REVIEW reentry digest={worlds[0][1]} new_world=1 saves=0" not in data:
        raise RuntimeError("Re-entry identity/save receipt absent")
    if list((profile/"Saved/SaveGames").glob("*.sav")):raise RuntimeError("Studio unexpectedly wrote journey saves")
    # Authored forest tile source and actual physical seat/ID receipt required,
    # not simply a successful material/terrain fixture.
    tiles=re.findall(r"STUDIO_ART tile=(-?\d+),(-?\d+) canopy=([01]) placements=(\d+)",data)
    for layer in ("0","1"):
        if not any(t[2]==layer and int(t[3])>0 for t in tiles):raise RuntimeError("Actual forest layer was not rendered")
    if "STUDIO_ART_TILE" not in data:raise RuntimeError("Missing native art owner receipt")
    sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
    from ArtEvidence import inspect_art
    art=inspect_art(data,tile_budget=320,production=production,spatial_layers=spatial_layers,geology_layers=geology_layers)
    if ground_trial:
        footprints=re.findall(r"STUDIO_GROUND_FOOTPRINT tile=(-?\d+),(-?\d+) dry=(\d+) rooted=(\d+) any=(\d+) overlap=(\d+) unknown=(\d+) owned_only=1 step_m=1",data)
        if not footprints:raise RuntimeError("Actual ground footprint witness missing")
        unique={}
        for x,y,d,r,a,o,u in footprints:
            key=(int(x),int(y));row=tuple(map(int,(d,r,a,o,u)))
            if key in unique and unique[key]!=row:raise RuntimeError("Actual ground footprint changed on reentry")
            unique[key]=row
        d,r,a,o,u=(sum(row[i] for row in unique.values()) for i in range(5))
        if not d or not 0<r<=a<=d or u:raise RuntimeError("Invalid actual measured ground footprint")
        art["ground_projected_envelope"]={"unique_tiles":len(unique),"dry_samples":d,"rooted_samples":r,"any_samples":a,"overlap_samples":o,"unknown_samples":u,"rooted_fraction":r/d,"optical_coverage_claim":False}
    if art["repeat_visits"]<1:raise RuntimeError("Native art re-entry identity was not witnessed")
    images={}
    for name in IMAGES:
        path=regular(profile,profile/"Saved/Screenshots"/(name+".png"))
        with path.open("rb") as f:header=f.read(24)
        if header[:8]!=b"\x89PNG\r\n\x1a\n" or header[12:16]!=b"IHDR":raise RuntimeError("Invalid native PNG")
        w,h=struct.unpack(">II",header[16:24])
        if (w,h)!=(1280,720) or path.stat().st_size<8192:raise RuntimeError("Incorrect actual frame dimensions")
        images[name]={"width":w,"height":h,"sha256":sha(path),"file":str(path)}
    identical_curtain=validate_distinct_route_images(images,curtain_review,ready)
    return {"status":"LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW","source":commit,"terrain_digest":worlds[0][1],
            "walk_cm":float(walks[0]),"actual_tile_records":len(tiles),"adaptive_terrain":adaptive,"scenic_arrival":scenic,"settled_render":rendered,"curtain_reviews":ready,"identical_opaque_cold_curtain":identical_curtain,"nanite_residency":residency,"ground_texture_readback":textures,"wind_owner":[{"phase":int(p),"amplitude":float(a),"wind_mps":float(w)} for p,a,w in wind],"native_art":art,"images":images,
            "saved_journey_authority":False,"package_built":False}

REGIONS=("Forest","Bank","Raised","Slope","Offtrail","ForestReturn")
COVERAGE_IMAGES=tuple("StudioCoverage"+scene+suffix for scene in REGIONS for suffix in ("Wide","Ground","GroundShifted","Walked"))+tuple("StudioCoverageForestWind"+suffix for suffix in ("A","B","C"))

def inspect_coverage(log,profile,commit,attempt,exit_code,ground_trial=False,production=False,spatial_layers=False,geology_layers=False,ground_ecology=False,ground_art_receipt=None,grass_sward_tier=0,oak_receipt=None):
    if exit_code!=0:raise RuntimeError("Actual coverage runtime exit failed")
    data=log.read_text(encoding="utf8",errors="replace")
    if re.findall(r"GENESIS_BUILD ([^\r\n]*)",data)!=[f"Studio {attempt} revision={commit[:8]}"] or "LogExit: Exiting." not in data or re.search(r"STUDIO_(?:COVERAGE FAIL|ART failed|WORLD refused)|Fatal error|Ensure condition|Failed to compile Material",data):
        raise RuntimeError("Exact coverage native stamp/terminal log failed")
    if data.count("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6")!=1:
        raise RuntimeError("All coverage scopes were not actually completed")
    _,adaptive=inspect_adaptive(data,1)
    scenic=inspect_scenic(data,1,ground_trial,ground_ecology)
    regions={}
    for scene in REGIONS:
        patterns={
            "anchor":r"STUDIO_COVERAGE_ANCHOR scene="+scene+r" (.+)",
            "lighting":r"STUDIO_COVERAGE_LIGHT scene="+scene+r" (.+)",
            "performance":r"STUDIO_COVERAGE_PERF scene="+scene+r" (.+)",
            "ground":r"STUDIO_COVERAGE_GROUND scene="+scene+r" (.+)",
            "ground_move":r"STUDIO_COVERAGE_GROUND_MOVE scene="+scene+r" (.+)",
            "seat":r"STUDIO_COVERAGE_SEAT scene="+scene+r" (.+)",
            "walk":r"STUDIO_COVERAGE_WALK scene="+scene+r" (.+)",
        }
        row={}
        for key,pattern in patterns.items():
            values=re.findall(pattern,data)
            if len(values)!=1:raise RuntimeError("Missing unique actual "+scene+" "+key)
            row[key]=values[0]
        if "frames=180" not in row["performance"] or "crouch=1" not in row["ground"] or "diagnostic=1" not in row["anchor"]:
            raise RuntimeError("Coverage measurement did not witness expected actual scope")
        if float(re.search(r"actual_cm=([.\d]+)",row["walk"])[1])<100:raise RuntimeError("Local real movement missing")
        if float(re.search(r"actual_cm=([.\d]+)",row["ground_move"])[1])<25:raise RuntimeError("Actual low lateral movement absent")
        regions[scene]=row
    def identity(value):
        return tuple(re.search(r"(?:^| )"+field+r"=([^ ]+)",value)[1] for field in ("planned_role","planned_id","xy_m","pose","ids"))
    for scene in ("Forest","Raised","ForestReturn"):
        actual=re.findall(r"STUDIO_COVERAGE_ITEM scene="+scene+r" (.+)",data)
        if len(actual)!=1:raise RuntimeError("Actual per-item surface/instance evidence absent: "+scene)
        item=actual[0]
        if re.search(r" id=([^ ]+)",item)[1]!=identity(regions[scene]["seat"])[1] or float(re.search(r" error_cm=([.\d]+)",item)[1])>1 or " native=1" not in item:
            raise RuntimeError("Actual stable seated instance mismatch "+scene)
        if scene in ("Forest","ForestReturn") and (" rooted=1" not in item or " wpo=1" not in item):raise RuntimeError("Actual fern root/WPO owner absent")
        regions[scene]["actual_item"]=item
    first=identity(regions["Forest"]["seat"])
    if first!=identity(regions["ForestReturn"]["seat"]) or first[0]!="4" or first[1]=="0000000000000000":
        raise RuntimeError("Same real fern anchor and tile identity not witnessed on return")
    x,y=map(float,first[2].split(",")); tile=f"{math.floor(x/16)},{math.floor(y/16)}"
    if f"STUDIO_ART_RETIRE tile={tile} canopy=0 pose={first[3]} ids={first[4]}" not in data:
        raise RuntimeError("Exact first forest detail tile not actually retired")
    world_timing=re.findall(r"STUDIO_WORLD_TIMING (.+)",data)
    stream_timing=[float(m) for m in re.findall(r"STUDIO_ART_TIME tile=-?\d+,-?\d+ canopy=[01] build_ms=([.\d]+)",data)]
    if len(world_timing)!=1 or not stream_timing or not all(math.isfinite(v) and v>=0 for v in stream_timing):
        raise RuntimeError("Missing actual cold entry and streaming timing scopes")
    stages=tuple("Coverage"+scene for scene in REGIONS)
    residency=nanite_residency(data,stages)
    textures=ground_texture_readback(data,stages,ground_trial,ground_ecology)
    wind=re.findall(r"STUDIO_COVERAGE_WIND scene=Forest (.+)",data)
    if len(wind)!=3 or [int(re.search(r"seq=(\d+)",v)[1]) for v in wind]!=[0,1,2]:
        raise RuntimeError("Temporal native wind frame sequence absent")
    if list((profile/"Saved/SaveGames").glob("*.sav")):raise RuntimeError("Studio coverage unexpectedly saved")
    images={}
    for name in COVERAGE_IMAGES:
        path=regular(profile,profile/"Saved/Screenshots"/(name+".png"))
        with path.open("rb") as f:header=f.read(24)
        if header[:8]!=b"\x89PNG\r\n\x1a\n" or header[12:16]!=b"IHDR":raise RuntimeError("Invalid actual coverage PNG")
        w,h=struct.unpack(">II",header[16:24])
        if (w,h)!=(1280,720) or path.stat().st_size<8192:raise RuntimeError("Wrong actual coverage frame dimensions")
        images[name]={"width":w,"height":h,"sha256":sha(path),"file":str(path)}
    if len({v["sha256"] for v in images.values()})!=len(images):raise RuntimeError("Duplicate coverage capture")
    sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
    from ArtEvidence import inspect_art
    if grass_sward_tier not in (0,1,2):raise ValueError("Invalid grass sward tier")
    art=inspect_art(data,tile_budget=320+{0:0,1:64,2:256}[grass_sward_tier],production=production,spatial_layers=spatial_layers,geology_layers=geology_layers,ground_art_receipt=ground_art_receipt,grass_sward_tier=grass_sward_tier,oak_receipt=oak_receipt)
    from GrassSwardEvidence import inspect as inspect_sward
    art["grass_sward"]=inspect_sward(data,grass_sward_tier)
    if ground_trial:
        footprints=re.findall(r"STUDIO_GROUND_FOOTPRINT tile=(-?\d+),(-?\d+) dry=(\d+) rooted=(\d+) any=(\d+) overlap=(\d+) unknown=(\d+) owned_only=1 step_m=1",data)
        if not footprints:raise RuntimeError("Actual ground footprint witness missing")
        unique={}
        for x,y,d,r,a,o,u in footprints:
            key=(int(x),int(y));row=tuple(map(int,(d,r,a,o,u)))
            if key in unique and unique[key]!=row:raise RuntimeError("Actual ground footprint changed on reentry")
            unique[key]=row
        d,r,a,o,u=(sum(row[i] for row in unique.values()) for i in range(5))
        if not d or not 0<r<=a<=d or u:raise RuntimeError("Invalid actual measured ground footprint")
        art["ground_projected_envelope"]={"unique_tiles":len(unique),"dry_samples":d,"rooted_samples":r,"any_samples":a,"overlap_samples":o,"unknown_samples":u,"rooted_fraction":r/d,"optical_coverage_claim":False}
    if art["repeat_visits"]<1 or "STUDIO_ART_RETIRE" not in data:raise RuntimeError("Actual terrain tile retirement/re-admission not witnessed")
    return {"status":"LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW","source":commit,"regions":regions,"adaptive_terrain":adaptive,"scenic_arrival":scenic,"nanite_residency":residency,"ground_texture_readback":textures,
            "cold_world_entry_timing":world_timing[0],"tile_build_ms":{"count":len(stream_timing),"max":max(stream_timing),"median":sorted(stream_timing)[len(stream_timing)//2]},"temporal_wind":wind,"native_art":art,"images":images,"diagnostic_relocations":True,
            "continuous_world_walk_claim":False,"branch_motion_acceptance":False,"package_built":False}

def foreign_native(owned=None):
    for p in psutil.process_iter(["name"]):
        name=(p.info["name"] or "").lower()
        if name not in {"unrealeditor.exe","unrealeditor-cmd.exe","shadercompileworker.exe","unrealbuildtool.exe","automationtool.exe"}:continue
        try:
            if owned is not None and (p.pid==owned.pid or any(x.pid==owned.pid for x in p.parents())):continue
            return True
        except psutil.NoSuchProcess:continue
        except (psutil.AccessDenied,OSError):return True
    return False

def stop_owned(child,owner):
    if child.poll() is not None:return
    children=owner.children(recursive=True)
    for p in reversed(children):
        try:p.terminate()
        except psutil.NoSuchProcess:pass
    child.terminate()
    _,alive=psutil.wait_procs(children+[owner],timeout=10)
    for p in alive:
        try:p.kill()
        except psutil.NoSuchProcess:pass
    child.wait(timeout=10)

def monitored(P,args,log,timeout,*,storage_operation=None):
    Storage=P.DStorageProfile
    explicit=Storage.studio_command_operation(args) if storage_operation is None else Storage.verified_stage(args,storage_operation)
    if not P.D_ONLY:explicit=Storage.PACKAGE
    with log.open("xb") as out:
        child=P.start_phase(args,out,storage_operation=explicit)
        owner=psutil.Process(child.pid);start=time.monotonic();last=start
        try:
            while child.poll() is None:
                if P.playing(review_pid=child.pid) or foreign_native(owner):
                    raise RuntimeError("Owner play or other native process appeared; yielding own exact phase")
                now=time.monotonic()
                if now-start>timeout:raise RuntimeError("Bounded native phase deadline exceeded")
                if now-last>10:P.preflight(explicit);last=now
                try:child.wait(timeout=1)
                except sp.TimeoutExpired:pass
        except BaseException:
            stop_owned(child,owner);raise
        return child.returncode,round(time.monotonic()-start,3)

def inspect_ecology(data):
    if "STUDIO_ECOLOGY mandatory tile budget overflow" in data:raise RuntimeError("Actual mandatory ecological hierarchy overflow")
    entries=re.findall(r"STUDIO_ECOLOGY_TILE tile=(-?\d+),(-?\d+) parents=(\d+) companions=(\d+) young=(\d+) deadfall=(\d+) ledges=(\d+) bank=(\d+) mass_requested=(\d+) mass_budget_rejected=(\d+) mandatory_overflow=(\d+)",data)
    near=re.findall(r"STUDIO_ART tile=(-?\d+),(-?\d+) canopy=0 placements=(\d+)",data)
    if not entries or len(entries)!=len(near):raise RuntimeError("Actual ecological near tile receipts missing")
    unique={}
    for entry,tile in zip(entries,near):
        key=tuple(map(int,entry[:2]));values=tuple(map(int,entry[2:]));count=int(tile[2])
        if key!=tuple(map(int,tile[:2])) or values[-1]!=0 or values[-2]>values[-3] or values[0]+values[1]>count or any(v>count for v in values[:6]):
            raise RuntimeError("Actual ecological tile role/budget accounting mismatch")
        if key in unique and unique[key]!=values:raise RuntimeError("Actual ecological tile re-admission differed")
        unique[key]=values
    names=("parents","companions","young","deadfall","ledges","bank","mass_requested","mass_budget_rejected","mandatory_overflow")
    total={name:sum(row[i] for row in unique.values()) for i,name in enumerate(names)}
    if not total["parents"] or not total["companions"] or not total["young"]:raise RuntimeError("Native ecological hierarchy or medium growth absent")
    return {"unique_near_tiles":len(unique),"actual_unique_counts":total,"explicit_optional_budget_only":True,"visual_review_required":True,"all_rock_log_bank_categories_witnessed":all(total[k]>0 for k in ("deadfall","ledges","bank"))}

def inspect_light(data,coverage,reference,grade=False):
    stages=tuple("Coverage"+name for name in REGIONS) if coverage else ("ArrivalCold","ArrivalSettled","ReentryCold","ReentrySettled")
    profile="reference_key" if reference else "baseline"
    result={}
    for stage in stages:
        row=re.findall(r"STUDIO_LIGHT_STAGE stage="+stage+r" frame=(\d+) profile=(\S+) gi_method=(-?[.\d]+) lumen_diffuse=(-?[.\d]+) hardware_lumen=(-?[.\d]+) vsm=(-?[.\d]+) volumetric=(-?[.\d]+) fog=(-?[.\d]+)",data)
        if len(row)!=1 or row[0][1]!=profile:raise RuntimeError("Actual native lighting profile missing: "+stage)
        frame=row[0][0]
        evidence={}
        for kind in ("KEY","SKY","FOG","CAMERA","MAT"):
            actual=re.findall(r"STUDIO_LIGHT_"+kind+r" stage="+stage+r" frame="+frame+r" (.+)",data)
            if not actual or (kind!="MAT" and len(actual)!=1):raise RuntimeError("Actual lighting readback missing: "+stage+" "+kind)
            evidence[kind.lower()]=actual
        climate=re.findall(r"STUDIO_LIGHT_CLIMATE stage="+stage+r" time=([.\d]+) rain=([.\d]+) wet=([.\d]+) wind=(-?[.\d]+),(-?[.\d]+)",data)
        if len(climate)!=1:raise RuntimeError("Actual local climate readback missing: "+stage)
        grade_row=re.findall(r"STUDIO_LIGHT_GRADE stage="+stage+r" frame="+frame+r" reference_requested=([01]) (.+)",data)
        if len(grade_row)!=1 or grade_row[0][0]!=str(int(grade)):raise RuntimeError("Actual native grade profile missing: "+stage)
        result[stage]={"frame":int(frame),"owner_profile":profile,"native_settings":row[0][2:],"actual":evidence,"climate":climate[0],"grade":grade_row[0]}
    visits=1 if coverage else 2
    base=re.findall(r"STUDIO_LIGHT_BASE owner_angle=([^\r\n]+)",data)
    admitted=re.findall(r"STUDIO_REFERENCE_KEY admitted=([01]) key=([.\d]+) kelvin=([.\d]+) pitch=(-?[.\d]+) yaw=(-?[.\d]+) sky=([.\d]+) capture=([01])",data)
    released=re.findall(r"STUDIO_REFERENCE_KEY released owned=([01]) key=(-?[.\d]+) sky=(-?[.\d]+)",data)
    if len(base)!=visits:raise RuntimeError("Exact existing climate owner baseline missing")
    if reference:
        if len(admitted)!=visits or len(released)!=visits or any(a[0]!="1" or a[-1]!="1" or abs(float(a[1])-9.6)>.001 or abs(float(a[2])-4750.)>.01 or abs(float(a[3])+31.)>.001 or abs(float(a[4])-142.)>.001 or abs(float(a[5])-1.15)>.001 for a in admitted) or any(r[0]!="1" for r in released):
            raise RuntimeError("Actual reference key/sky acquisition or owned restoration missing")
    elif admitted or released:raise RuntimeError("Baseline unexpectedly acquired reference key")
    preserved=re.findall(r"STUDIO_REFERENCE_GRADE frame=(\d+) preserved_incoming=1 (.+)",data)
    if (grade and not preserved) or (not grade and preserved):raise RuntimeError("Actual walking lens grade ownership mismatch")
    return {"profile":profile,"reference_grade":bool(grade),"preserved_incoming":preserved,"existing_baselines":base,"admitted":admitted,"released":released,"stages":result,"visual_review_required":True,"camera_cache_not_final_gbuffer":True}

def qualify(commit,attempt,copy_root=None,coverage=False,reuse_attempt=None,ground_trial_receipt=None,curtain_review=False,reviewed_replay=False,ground_life_review=False,lighting_readback=False,reference_key=False,reference_grade=False,reviewed_professional_replay=False,cc0_trial_receipt=None,cc0_production=False,reference_volume=False,hydraulic_witness=False,hydraulic_close_witness=False,ground_art_trial=None,local_preview=False):
    if local_preview and (not ground_trial_receipt or not cc0_trial_receipt or not cc0_production or not ground_life_review or ground_art_trial or reference_key or reference_grade or reference_volume or reviewed_replay or reviewed_professional_replay or (coverage and not hydraulic_close_witness) or (not coverage and not curtain_review)):
        raise ValueError("Named local preview requires exact V1/CC0 and real menu+curtain or full geographic close/contact scopes, no experiments")
    if hydraulic_close_witness and not hydraulic_witness:raise ValueError("Actual hydraulic close witness requires hydraulic coverage")
    if hydraulic_witness and (not coverage or reviewed_replay or reviewed_professional_replay):raise ValueError("Actual hydraulic witness requires fresh exact geographic coverage")
    head=git("rev-parse","HEAD").strip()
    if git("status","--porcelain"):raise RuntimeError("Clean exact source required")
    if reviewed_replay:
        if commit!="c5bb4106e2ad13906735a786fa6acb811e032d4c" or reuse_attempt!="dense-layered2" or not coverage or curtain_review:
            raise RuntimeError("Offline-admitted exact prior curtain route only permits separate geographic coverage")
        changed=set(git("diff","--name-only",commit,head).splitlines())
        if changed!={"Tools/StudioNative.py","Tools/StudioCurtainEvidenceReplay.py"}:
            raise RuntimeError("Native source must remain unchanged; only reviewed evidence parser/driver changed")
    elif reviewed_professional_replay:
        if commit!="4c9abc5ad91f6e8141fadde10b25c95d3ade5318" or reuse_attempt!="professional-base" or coverage or not curtain_review or not reference_grade or reference_key or not lighting_readback:
            raise RuntimeError("Exact offline-reconciled native baseline only permits same-DLL grade-only review")
        changed=set(git("diff","--name-only",commit,head).splitlines())
        if changed!={"Tools/StudioNative.py","Tools/StudioProfessionalEvidenceReplay.py","Tests/WildwoodStudio/WindBatchEvidence.py","Tests/WildwoodStudio/TestWindBatchEvidence.py"}:
            raise RuntimeError("No native source changes permitted for reviewed same-DLL route")
    elif head!=commit:raise RuntimeError("Clean exact source required")
    copy=Path(copy_root) if copy_root else PROJECT_ROOT/commit[:12]
    if not copy.is_absolute() or copy.parent!=PROJECT_ROOT or copy.resolve()!=copy:raise RuntimeError("Exact isolated Studio copy root required")
    receipt=regular(copy,copy/"studio-copy.json");record=json.loads(receipt.read_text())
    if copy.name!=commit[:12]:
        repair=record.get("repair",{})
        if copy.name!=repair.get("origin_source",repair.get("previous_source",""))[:12] or not re.fullmatch("[a-f0-9]{40}",repair.get("previous_source","")):
            raise RuntimeError("Exact repaired Studio lineage required")
        archived=copy/"source-repair-history"/(repair["previous_source"][:12]+"--"+commit[:12])/"studio-copy.before.json"
        if sha(regular(copy,archived))!=repair.get("previous_copy_receipt_sha256"):raise RuntimeError("Prior Studio receipt changed")
    work=copy/"Project"
    if record.get("source")!=commit or Path(record.get("project",""))!=work or record.get("package_built") is not False or record.get("saved_journey_authority") is not False:
        raise RuntimeError("Exact isolated project copy receipt mismatch")
    for rel,field in (("UnwrittenLands.uproject","project_sha256"),("Config/DefaultEngine.ini","private_renderer_sha256")):
        if sha(regular(work,work/rel))!=record[field]:raise RuntimeError("Project copy changed")
    if source_identity(commit,work)!=record["source_tree_sha256"]:raise RuntimeError("Exact copied source tree changed")
    if coverage and curtain_review:raise ValueError("Player curtain and direct geographic review are distinct routes")
    if (reference_key or reference_grade or reference_volume) and not lighting_readback:raise ValueError("Private reference profile requires actual lighting readback")
    trial=bool(ground_trial_receipt)
    if trial:
        author=record.get("repair",{}).get("ground_author") or {}
        author_path=Path(ground_trial_receipt)
        if Path(author.get("receipt",""))!=author_path or sha(regular(ROOT,author_path))!=author.get("receipt_sha256") or author.get("runtime_trial_flag")!="-WildwoodStudioGroundTrial":
            raise RuntimeError("Exact approved additive ground-author receipt required for explicit trial")
        rows=author.get("verified_packages",[])
        if len(rows)!=2:raise RuntimeError("Exact authored two-package closure missing")
        for row in rows:
            asset=regular(work,work/row["relative_path"])
            if asset.stat().st_size!=row["bytes"] or sha(asset)!=row["sha256"]:raise RuntimeError("Verified authored ground package changed")
    cc0=bool(cc0_trial_receipt)
    if cc0_production and not cc0:raise ValueError("Exact transferred CC0 receipt required for production")
    if reference_volume and (reference_key or reference_grade):raise ValueError("Volume-only reference comparison required")
    if cc0:
        if not trial or (not cc0_production and (not curtain_review or coverage)) or (cc0_production and not (curtain_review or coverage)):raise ValueError("Private CC0 appearance requires layered ground and actual curtain route, or explicit production coverage")
        sealed=record.get("repair",{}).get("cc0_transfer",{})
        if Path(sealed.get("receipt",""))!=Path(cc0_trial_receipt) or sha(regular(ROOT,Path(cc0_trial_receipt)))!=sealed.get("sha256"):
            raise RuntimeError("Exact actual transferred private CC0 package seal required")
        imported=json.loads(Path(cc0_trial_receipt).read_text())
        if imported["status"]!="PRIVATE_CC0_ASSET_COPY_PASS_RUNTIME_UNQUALIFIED" or imported["runtime_registered"] is not False or imported["candidate_lod0_count"]!=28 or len(imported["private_files"])!=59:
            raise RuntimeError("Actual transferred CC0 assets retain native motion/contact qualification gap")
        for row in imported["private_files"]:
            asset=regular(work,work/row["package"])
            if asset.stat().st_size!=row["bytes"] or sha(asset)!=row["sha256"]:raise RuntimeError("Private CC0 package changed")
    tag=f"{commit[:8]}-{attempt}"
    result=ROOT/"Evidence"/f"studio-native-{tag}-result.json"
    compile_log=ROOT/"Evidence"/f"studio-native-{tag}-Editor.log"
    game_log=ROOT/"Evidence"/f"studio-native-{tag}-Game.log"
    process_log=ROOT/"Evidence"/f"studio-native-{tag}-Game.process.log"
    profile=ROOT/"Tests"/(f"WayfinderTest-Studio-Coverage-{tag}" if coverage else f"WayfinderTest-Studio-{tag}")
    if any(p.exists() for p in (result,compile_log,game_log,process_log,profile)):raise RuntimeError("Fresh proof identity required")
    ground_art=None
    if ground_art_trial:
        if not coverage or not trial or not cc0_production or reviewed_replay or reviewed_professional_replay:
            raise RuntimeError("Ground art requires fresh private full geographic + prior rooted palette")
        sys.path.insert(0,str(REPO/"Tools/WildwoodStudio"))
        from GroundArtTrialNativeAdmission import trial_inputs,install_private_receipt,observe
        ground_art=trial_inputs(work,attempt,*ground_art_trial)

    os.environ["UNWRITTEN_D_BUILD"]="1"
    import Package as P
    def player_window():
        if P.playing() or foreign_native():raise RuntimeError("Owner or native worker active")
    P.player_window=player_window
    out={"status":"BLOCKED","source":commit,"project":str(work),"profile":str(profile),
         "runtime":"editor_game","publication_authority":False,"copy_receipt_sha256":sha(receipt),"ground_profile":"height_blend" if trial else "exact_reference","ground_author_sha256":author["receipt_sha256"] if trial else None,"curtain_review":bool(curtain_review),"ground_life_review":bool(ground_life_review),"lighting_readback":bool(lighting_readback),"reference_key":bool(reference_key),"reference_grade":bool(reference_grade),"cc0_trial":cc0 and not cc0_production,"cc0_production":bool(cc0_production),"reference_volume":bool(reference_volume),"cc0_transfer_sha256":sealed["sha256"] if cc0 else None}
    with P.lock("worker"):
        player_window();P.preflight()
        if P.ACTIVE.exists() or P.PENDING.exists():raise RuntimeError("Canonical worker receipt active")
        P.write(result,out)
        try:
            stamp=work/"Intermediate/GenesisBuild.h"
            stamp.parent.mkdir(exist_ok=True)
            stamp_attempt=reuse_attempt or attempt
            material=f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {stamp_attempt}"); inline constexpr auto Revision=TEXT("{commit[:8]}"); }}\n'
            if stamp.exists() and stamp.read_text()!=material:raise RuntimeError("Prior build stamp belongs to a different proof")
            if not stamp.exists() and reuse_attempt:raise RuntimeError("Prior native stamp absent")
            if not stamp.exists():stamp.write_text(material,encoding="ascii",newline="\n")
            out.update(status="RUNNING");P.write(result,out)
            dll=regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll",present=bool(reuse_attempt)) if reuse_attempt else None
            if reuse_attempt:
                if reuse_attempt==attempt:raise RuntimeError("Reused build must have a distinct proof attempt")
                predecessor=regular(ROOT,ROOT/"Evidence"/f"studio-native-{commit[:8]}-{reuse_attempt}{'-replay' if reviewed_replay or reviewed_professional_replay else ''}-result.json")
                if reviewed_replay:
                    if sha(predecessor)!="20bcd0dcedf8f9d391a66f3b97246bdac1565d005a3c1da8d5acb03977ccc4af":
                        raise RuntimeError("Exact offline evidence replay receipt changed")
                    failed=regular(ROOT,ROOT/"Evidence"/f"studio-native-{commit[:8]}-{reuse_attempt}-result.json")
                    if sha(failed)!="d7fb3663a35c03f7f55f9b84a6589988efd96376deeeb13bd3c9bbffcca5712a":
                        raise RuntimeError("Original wrapper failure receipt changed")
                if reviewed_professional_replay:
                    if sha(predecessor)!="98807646818b4e533091a521a6781d7a338fa70b2fcd4c272d0139a08e74cbd9":
                        raise RuntimeError("Exact professional offline reconciliation changed")
                    failed=regular(ROOT,ROOT/"Evidence"/"studio-native-4c9abc5a-professional-base-result.json")
                    raw=regular(ROOT,ROOT/"Evidence"/"studio-native-4c9abc5a-professional-base-Game.log")
                    if sha(failed)!="d0c1908ceab5b3217b7ef75e2ec1292900f7e2a59f88434be4de4f05f945040c" or sha(raw)!="bbbf1244d1630993e738c7420f6363bb10a3719cec6609751794dc0f4a878eb8":
                        raise RuntimeError("Original actual wrapper failure or log changed")
                prior=json.loads(predecessor.read_text())
                if prior.get("source")!=commit or prior.get("status") not in ("LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW","LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW") or prior.get("editor_exit")!=0 or prior.get("game_exit")!=0 or prior.get("copy_receipt_sha256")!=sha(receipt) or prior.get("editor_dll_sha256")!=sha(dll):
                    raise RuntimeError("Exact retired editor proof/unchanged DLL required to reuse native build")
                if not stamp.exists() or stamp.read_text()!=material:raise RuntimeError("Exact prior native build stamp missing")
                out.update(editor_exit=0,editor_seconds=0,editor_dll_sha256=sha(dll),reused_editor=True,prior_qualification=str(predecessor),prior_qualification_sha256=sha(predecessor),executable_stamp_attempt=reuse_attempt);P.write(result,out)
            else:
                ec,etime=monitored(P,[P.UE/"Engine/Build/BatchFiles/Build.bat","UnwrittenLandsEditor","Win64","Development",f"-Project={work/'UnwrittenLands.uproject'}","-MaxParallelActions=2","-NoHotReloadFromIDE"],compile_log,2700)
                out.update(editor_exit=ec,editor_seconds=etime);P.write(result,out)
                if ec!=0 or "Result: Succeeded" not in compile_log.read_text(errors="replace"):raise RuntimeError("Actual native compile failed")
                dll=regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll")
                out["editor_dll_sha256"]=sha(dll)
            profile.mkdir()
            if local_preview:
                import StudioLocalPreview as Local
                Local.seed_settings(profile,"Windows",1280,720);Local.seed_settings(profile,"WindowsEditor",1280,720)
            if ground_art:
                # Profile is still empty and exact native worker lease is held.
                install_private_receipt(profile,ground_art_trial[2],ground_art_trial[3])
                out["ground_art_trial"]=ground_art
                P.write(result,out)

            args=[P.UE/"Engine/Binaries/Win64/UnrealEditor.exe",work/"UnwrittenLands.uproject",
                  "/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode"+("?WildwoodStudio01" if coverage else ""),
                  "-game","-unattended","-RenderOffscreen","-WaymarkTest","-WayfinderReview",
                  "-WildwoodStudioProject","-WildwoodStudioCoverage" if coverage else "-WildwoodStudioReview",*(["-StudioSeatWitness"] if coverage or cc0 else []),*(["-StudioCC0AssetsReview"] if cc0 and not cc0_production else []),*(["-StudioCC0Production"] if cc0_production and not local_preview else []),*(["-WildwoodStudioGroundTrial","-StudioGroundFootprintWitness"] if trial and not local_preview else []),*(["-WildwoodStudioCurtainReview"] if curtain_review else []),*(["-StudioGroundLifeWitness"] if ground_life_review else []),*(["-StudioLightingReadback"] if lighting_readback else []),*(["-StudioReferenceKey"] if reference_key else []),*(["-StudioReferenceGrade"] if reference_grade else []),*(["-StudioReferenceVolume"] if reference_volume else []),"-SaveToUserDir",f"-UserDir={profile}",
                  "-ForceRes","-ResX=1280","-ResY=720","-Windowed","-NoSplash","-NoSound",f"-ABSLOG={game_log}"]
            if local_preview:args.extend((Local.FLAG,"-StudioGroundFootprintWitness"))
            if ground_art:args.append("-StudioGroundArtTrial")
            if hydraulic_witness:args.append("-StudioHydraulicWitness")
            if hydraulic_close_witness:
                args.append("-StudioHydraulicCloseWitness")
                if "-StudioGroundLifeWitness" not in args:args.append("-StudioGroundLifeWitness")
            ec,gtime=monitored(P,args,process_log,900)
            out.update(game_exit=ec,game_seconds=gtime);P.write(result,out)
            if sha(dll)!=out["editor_dll_sha256"]:raise RuntimeError("Editor artifact changed")
            out.update(inspect_coverage(game_log,profile,commit,stamp_attempt,ec,trial,cc0_production,spatial_layers=local_preview,geology_layers=local_preview,ground_art_receipt=ground_art_trial[2] if ground_art else None) if coverage else inspect(game_log,profile,commit,stamp_attempt,ec,trial,curtain_review,cc0_production,spatial_layers=local_preview,geology_layers=local_preview))
            raw=game_log.read_text(errors="replace")
            if local_preview:
                stages=tuple("Coverage"+name for name in REGIONS) if coverage else ("ArrivalSettled","ReentrySettled")
                out["local_preview_runtime"]=Local.inspect_runtime(raw,stages,1 if coverage else 2)
                if coverage:
                    seats=re.findall(r"STUDIO_(?:COVERAGE|HYDRAULIC)_SEAT_RESIDENCY scene=(\w+) nominal_m=([-\d.]+),([-\d.]+) actual_seat_m=([-\d.]+),([-\d.]+) near=\d+ canopy=\d+ required_near_radius=4 required_canopy_radius=8",raw)
                    expected=list(REGIONS)+["Shore","PondOutlet"]
                    if [row[0] for row in seats]!=expected or any((float(x)-float(a))**2+(float(y)-float(b))**2>3.3**2 for _,x,y,a,b in seats):raise RuntimeError("Actual local preview eight physically seated regions required")
                    out["actual_seated_geographic_regions"]=expected
                    ready=re.findall(r"STUDIO_CAPTURE_READY stage=(\S+) frame=(\d+) shaders=0 assets=0 compiling=0 editor_manager=([01]) streak=(\d+)",raw)
                    required={name+suffix for name in REGIONS for suffix in ("Wide","WidePostDiagnostic","Ground","GroundShifted","Walked")}|{"ForestWindA","ForestWindB","ForestWindC","ShoreWide","ShoreWalked","PondOutletLow","PondOutletShifted"}
                    if not required<={row[0] for row in ready}:raise RuntimeError("Actual local preview capture readiness missing")
                    out["actual_capture_readiness"]=ready
                else:
                    for stage in stages:
                        if not re.search(r"STUDIO_CAPTURE_READY stage="+stage+r" frame=\d+ shaders=0 assets=0 compiling=0 editor_manager=1 streak=\d+",raw):raise RuntimeError("Actual local preview entry/reentry shader readiness missing")
            if ground_art:
                out["actual_ground_art"]=observe(raw,ground_art["trial_receipt_sha256"],ground_art_trial[2])

            if hydraulic_witness:
                sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
                from HydraulicEvidence import inspect as inspect_hydraulic
                out["actual_hydraulic"]=inspect_hydraulic(raw,profile,hydraulic_close_witness)
                if local_preview:out["actual_hydraulic_geometry"]=out["actual_hydraulic"]
            if git("ls-tree",commit,"Source/UnwrittenLands/WildwoodStudio/ForestEcology.h").strip():
                out["native_ecology"]=inspect_ecology(raw)
            if ground_life_review:
                sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
                from StudioLifeEvidence import inspect as inspect_life
                try:
                    observed=inspect_life(raw)
                    out["ground_life"]={"status":"MEASURED_ACTUAL_GROUND_LIFE" if observed["all_categories_qualified"] else "PARTIAL_ACTUAL_GROUND_LIFE",**observed}
                except ValueError as exc:
                    out["ground_life"]={"status":"NOT_QUALIFIED","reason":str(exc),"native_visual_review_required":True}
            if git("ls-tree",commit,"Source/UnwrittenLands/WildwoodStudio/StudioWindBudget.h").strip():
                sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
                from WindBatchEvidence import inspect as inspect_wind_batches
                stages=tuple("Coverage"+name for name in REGIONS) if coverage else ("ArrivalCold","ArrivalSettled","ReentryCold","ReentrySettled")
                out["actual_shared_wind"]=inspect_wind_batches(raw,stages,1 if coverage else 2)
            if cc0 and not cc0_production:
                sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
                from CC0TrialEvidence import inspect as inspect_cc0
                out["actual_cc0_trial"]=inspect_cc0(raw,sealed["sha256"])
            if cc0_production:
                sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
                from CC0ProductionEvidence import inspect as inspect_cc0_production
                stages=tuple("Coverage"+n for n in REGIONS) if coverage else ("ArrivalCold","ArrivalSettled","ReentryCold","ReentrySettled")
                out["actual_cc0_production"]=inspect_cc0_production(raw,stages,1 if coverage else 2)
            if reference_volume:
                visits=1 if coverage else 2
                if raw.count("STUDIO_REFERENCE_VOLUME admitted=1 changed=1 before=0 after=1")!=visits or raw.count("STUDIO_REFERENCE_VOLUME released=1")!=visits:raise RuntimeError("Actual reference volume ownership and restoration missing")
                out["actual_volume_owner"]=True
            if lighting_readback:out["actual_lighting"]=inspect_light(raw,coverage,reference_key,reference_grade)
            P.write(result,out)
        except BaseException as exc:
            out.update(status="FAIL",error=str(exc));P.write(result,out);raise
    return out

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument("--qualify",action="store_true",required=True)
    parser.add_argument("--sha",required=True);parser.add_argument("--attempt",required=True)
    parser.add_argument("--owner-native-slot-reviewed",action="store_true",required=True)
    parser.add_argument("--copy-root",help="Explicit retained Studio project after verified narrow source repair")
    parser.add_argument("--local-preview",action="store_true",help="Exact named V1/CC0 isolated local playable settings, no experimental flags")
    parser.add_argument("--coverage",action="store_true",help="Separate deterministic coverage/measurement after basic real menu route")
    parser.add_argument("--reuse-native-attempt",help="Exact retired passing same-source DLL/stamp, separate new route evidence")
    parser.add_argument("--ground-trial-receipt",type=Path,help="Exact additive ground author/fresh verification receipt; opt-in trial only")
    parser.add_argument("--curtain-review",action="store_true",help="Actual player entrance curtain, separate from raw cold diagnostic")
    parser.add_argument("--reviewed-replay",action="store_true",help="Exact c5bb retired technical route reaudited from immutable logs; coverage only")
    parser.add_argument("--ground-life-review",action="store_true",help="Actual sole and ground response witness; separate completeness scope")
    parser.add_argument("--lighting-readback",action="store_true",help="Actual existing map key/sky/fog/renderer/material witness")
    parser.add_argument("--reference-key",action="store_true",help="Private exact reference key/sky profile, only with native readback")
    parser.add_argument("--reference-grade",action="store_true",help="Private exact authored-style walking lens, only with native readback")
    parser.add_argument("--reviewed-professional-replay",action="store_true",help="Exact retired professional baseline re-audit, only same-DLL grade-only review")
    parser.add_argument("--cc0-trial-receipt",type=Path,help="Exact actual private fresh package transfer, appearance only")
    parser.add_argument("--cc0-production",action="store_true",help="Private dynamic all-tile CC0 production review")
    parser.add_argument("--reference-volume",action="store_true",help="Private volumetric component-only reference comparison")
    parser.add_argument("--hydraulic-witness",action="store_true",help="Exact native shared water section/contact, matched Bank and additional actual shore coverage")
    parser.add_argument("--hydraulic-close-witness",action="store_true",help="Actual low Bank/pond outlet terrain depth, dry lateral contact and authored ground response")
    parser.add_argument("--ground-art-transfer",type=Path)
    parser.add_argument("--ground-art-transfer-sha")
    parser.add_argument("--ground-art-trial-receipt",type=Path)
    parser.add_argument("--ground-art-trial-receipt-sha")
    a=parser.parse_args()
    if not re.fullmatch("[a-f0-9]{40}",a.sha) or not re.fullmatch("[a-z0-9-]{1,24}",a.attempt):raise ValueError("Exact source and bounded attempt required")
    if a.reuse_native_attempt and not re.fullmatch("[a-z0-9-]{1,24}",a.reuse_native_attempt):raise ValueError("Bounded prior proof attempt required")
    fields=(a.ground_art_transfer,a.ground_art_transfer_sha,a.ground_art_trial_receipt,a.ground_art_trial_receipt_sha)
    if any(fields) and not all(fields):raise ValueError("Exact complete private ground-art inputs required")
    print(json.dumps(qualify(a.sha,a.attempt,a.copy_root,a.coverage,a.reuse_native_attempt,a.ground_trial_receipt,a.curtain_review,a.reviewed_replay,a.ground_life_review,a.lighting_readback,a.reference_key,a.reference_grade,a.reviewed_professional_replay,a.cc0_trial_receipt,a.cc0_production,a.reference_volume,a.hydraulic_witness,a.hydraulic_close_witness,fields if all(fields) else None,a.local_preview),indent=2))
if __name__=="__main__":main()
