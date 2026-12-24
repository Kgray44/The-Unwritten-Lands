"""Private native UE editor scene capture. Launch ONLY in fresh D: proof project.
One fresh empty proof map only, no authored asset writes. A transient scene actor set, real native WPO
material instances and real MPC controls; fixed orthographic views, unscaled assets.
Native validation required before any integration or claims.
"""
from pathlib import Path
import hashlib,json,math,os,time,traceback
import unreal as u
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
if ROOT!=Path(r"D:\UnwrittenLands\HornbeamRenderedProof") or os.environ.get("UNWRITTEN_HORNBEAM_RENDER")!="1":
    raise RuntimeError("Explicit isolated Hornbeam render admission required")
SAVED=ROOT/"Saved";INPUT=SAVED/"ProofInput.json";RAW=INPUT.read_bytes();DATA=json.loads(RAW)
assert hashlib.sha256(Path(__file__).read_bytes()).hexdigest()==DATA["capture_script_sha256"]
OUTPUT=SAVED/"NativeWind";OUTPUT.mkdir(exist_ok=False)
WIDTH,HEIGHT=1600,900
STATES=(("calm",0.,0.),("breeze",.35,.25),("gust",.85,.65))
ANGLES=(0,90)
PARAMS=("Wind Strength","Wind Noise")
MPC_PATH="/Game/MSPresets/MS_Foliage_Material/MaterialParameterCollection/MPC_GlobalFoliageActor"
def digest(path):
    with path.open("rb") as s:return hashlib.file_digest(s,"sha256").hexdigest()
def verify():
    assert INPUT.read_bytes()==RAW and digest(ROOT/"HornbeamRenderedProof.uproject")==DATA["project_sha256"]
    for r in DATA["files"]:
        p=(ROOT/r["package"]).resolve()
        assert p.is_relative_to(ROOT/"Content") and p.stat().st_size==r["bytes"] and digest(p)==r["sha256"],r["package"]
verify()
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
assert level.new_level("/Game/HornbeamProof_Empty",False),"Could not create isolated blank level"
level.editor_set_viewport_realtime(True)
world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
actors=u.get_editor_subsystem(u.EditorActorSubsystem)
assert world and actors and DATA["publication_authority"] is False
# Caller must choose the fresh empty editor level (not open an authored map).
assert not any(isinstance(a,u.StaticMeshActor) for a in actors.get_all_level_actors()),"Empty isolated level required"
mpc=u.load_asset(MPC_PATH);assert isinstance(mpc,u.MaterialParameterCollection)
material=u.MaterialEditingLibrary
ml=u.MaterialLibrary
scalar_names={str(p.get_editor_property("parameter_name")) for p in mpc.get_editor_property("scalar_parameters")}
vector_names={str(p.get_editor_property("parameter_name")) for p in mpc.get_editor_property("vector_parameters")}
assert set(PARAMS)|{"Wind Speed","Wind Tiling"}<=scalar_names and "Wind Direction" in vector_names,"Missing actual native collection controls"
original={n:ml.get_scalar_parameter_value(world,mpc,n) for n in (*PARAMS,"Wind Speed","Wind Tiling")}
original_direction=ml.get_vector_parameter_value(world,mpc,"Wind Direction")
made=[];handle=None;row=None;tree=None;camera=None;rt=None
report={"status":"RUNNING","native_only":True,"publication_authority":False,"input_sha256":digest(INPUT),
        "angles":ANGLES,"states":STATES,"results":[],"renderer":"native isolated SceneCapture2D, not packaged gameplay or production instancing"}
def save_report():
    (OUTPUT/"result.json").write_text(json.dumps(report,indent=2,allow_nan=False),encoding="utf8")
def spawn(cls,pos,rot=None):
    actor=actors.spawn_actor_from_class(cls,pos,rot or u.Rotator(),transient=True)
    assert actor;made.append(actor);return actor
def package(obj):return obj.get_path_name().split(".",1)[0]
def close(status,reason=""):
    global handle
    if handle is not None:u.unregister_slate_post_tick_callback(handle);handle=None
    for n,value in original.items():ml.set_scalar_parameter_value(world,mpc,n,value)
    ml.set_vector_parameter_value(world,mpc,"Wind Direction",original_direction)
    for a in reversed(made):
        if u.SystemLibrary.is_valid(a):actors.destroy_actor(a)
    report["status"]=status;report["reason"]=reason
    if status!="YIELDED":
        try:verify();report["source_unchanged"]=True
        except Exception as e:report["status"]="FAILED_SOURCE_INTEGRITY";report["reason"]=str(e)
    save_report();u.log("HORNBEAM_RENDER_"+report["status"])
    # Do not save populated level or authored packages or touch existing assets.
    u.EditorPythonScripting.set_keep_python_script_alive(False)
    u.SystemLibrary.quit_editor()
def asset_bindings(mesh,expected):
    actual=[]
    for slot,saved in zip(mesh.get_editor_property("static_materials"),expected["slots"],strict=True):
        mi=slot.get_editor_property("material_interface")
        assert mi and mi.get_path_name()==saved["source"],"source material substituted"
        if saved["master"].endswith("/MA_Foliage"):
            props={}
            for name in ("Advanced Wind","Animate Level 1","Animate Level 2","Animate Level 3","Animate Level 4"):
                props[name]=bool(material.get_material_instance_static_switch_parameter_value(mi,name))
            for name in ("Position and Index Texture","X-Vector And X-Extent Texture"):
                tex=material.get_material_instance_texture_parameter_value(mi,name)
                props[name]=package(tex) if tex else None
        else:props={}
        actual.append({"source":mi.get_path_name(),"props":props})
    return actual
def select(index):
    global row,tree,camera,rt,angle,state,shot,clock
    if tree is not None:
        actors.destroy_actor(tree);made.remove(tree)
    spec=DATA["specimens"][index];mesh=u.load_asset(spec["asset"]);assert isinstance(mesh,u.StaticMesh)
    b=mesh.get_bounds(); h=b.box_extent.z*2.; origin=b.origin
    assert abs(h*.01-spec["height_m"])<.001 and abs(origin.z-b.box_extent.z-spec["root_min_cm"])<.1
    tree=spawn(u.StaticMeshActor,u.Vector(0,0,-spec["root_min_cm"]))
    c=tree.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(mesh);assert c.get_editor_property("static_mesh")==mesh
    c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_editor_property("evaluate_world_position_offset",True)
    bindings=asset_bindings(mesh,spec)
    pp=set("/Game/"+p.removeprefix("Content/").removesuffix(".uasset") for p in spec["pp_textures"])
    native_branch_slots=[b for b in bindings if b["props"].get("Advanced Wind") and any(b["props"].get("Animate Level "+str(i)) for i in (2,3,4)) and
                         {b["props"].get("Position and Index Texture"),b["props"].get("X-Vector And X-Extent Texture")}==pp]
    row={"asset":spec["asset"],"native_height_m":spec["height_m"],"root_min_cm":spec["root_min_cm"],"scale":[1,1,1],
         "materials":bindings,"actual_advanced_branch_slots":len(native_branch_slots),"bounds_cm":spec["bounds_cm"],"views":[]}
    report["results"].append(row)
    angle=state=shot=0;view();wind();clock=time.monotonic()+2
def vec(v):return [v.x,v.y,v.z]
def rot(r):return [r.pitch,r.yaw,r.roll]
def view():
    spec=DATA["specimens"][idx];h=spec["height_m"]*100;theta=math.radians(ANGLES[angle])
    # Root is mesh origin projected at z=0 and ground has actual native root-min.
    # Bounds centre is not assumed to be the trunk centre in x/y.
    center=u.Vector(0,0,h*.50)
    direction=u.Vector(math.cos(theta),math.sin(theta),0)
    location=center+direction*max(h*3,5000)
    rotation=u.MathLibrary.find_look_at_rotation(location,center)
    camera.set_actor_location_and_rotation(location,rotation,False,False)
    cc=camera.get_editor_property("capture_component2d")
    meshw=spec["bounds_cm"][1 if angle==0 else 0]
    ow=max(h*WIDTH/HEIGHT*1.25,meshw*1.45)
    cc.set_editor_property("ortho_width",ow)
    px=WIDTH/ow;cx,cy=WIDTH/2,HEIGHT/2
    root=[cx,cy+h*.5*px];top=[cx,cy-h*.5*px]
    crown_y=cy+(h*.5-h*.72)*px;side=meshw*.375*px
    left=[cx-side,crown_y];right=[cx+side,crown_y]
    p=[spec["asset"],"fixed",",".join(map(str,root)),",".join(map(str,top)),",".join(map(str,left)),",".join(map(str,right)),f"{WIDTH},{HEIGHT}"]
    row["views"].append({"yaw":ANGLES[angle],"camera":vec(camera.get_actor_location()),"rotation":rot(camera.get_actor_rotation()),"center":vec(center),"ortho_width_cm":ow,"projection":p,"frames":{k:[] for k,_,_ in STATES}})
def wind():
    name,amp,noise=STATES[state]
    for k,v in zip(PARAMS,(amp,noise)):ml.set_scalar_parameter_value(world,mpc,k,v)
    readback={k:ml.get_scalar_parameter_value(world,mpc,k) for k in PARAMS}
    assert all(abs(readback[k]-v)<.0001 for k,v in zip(PARAMS,(amp,noise))),"Wind MPC did not honor requested witness setting"
    row["views"][-1].setdefault("readback",{})[name]=readback
    # These are actual artist material coefficients, NOT calibrated m/s.
def snapshot():
    spec=DATA["specimens"][idx];name=STATES[state][0]
    fixed=row["views"][-1]
    assert all(abs(a-b)<.001 for a,b in zip(vec(camera.get_actor_location()),fixed["camera"]))
    assert all(abs(a-b)<.001 for a,b in zip(rot(camera.get_actor_rotation()),fixed["rotation"]))
    assert abs(camera.get_editor_property("capture_component2d").get_editor_property("ortho_width")-fixed["ortho_width_cm"])<.01
    assert all(abs(a-b)<.0001 for a,b in zip(vec(tree.get_actor_scale3d()),[1.,1.,1.]))
    assert all(abs(a-b)<.001 for a,b in zip(vec(tree.get_actor_location()),[0.,0.,-spec["root_min_cm"]]))
    r=tree.get_actor_rotation();assert max(abs(r.pitch),abs(r.yaw),abs(r.roll))<.0001,"No whole-object animation permitted"
    readback={k:ml.get_scalar_parameter_value(world,mpc,k) for k in PARAMS}
    assert all(abs(readback[k]-v)<.0001 for k,v in zip(PARAMS,STATES[state][1:]))
    leaf=spec["asset"].rsplit("/",1)[-1]
    target=f"{leaf}-angle{ANGLES[angle]}-{name}-{shot}.png"
    # Explicit render capture, then export on the following editor tick.
    camera.get_editor_property("capture_component2d").capture_scene()
    return target
def tick(delta):
    global idx,angle,state,shot,clock,pending
    try:
        signal=os.environ.get("UNWRITTEN_REVIEW_YIELD")
        if signal and Path(signal).is_file():close("YIELDED","Player priority");return
        now=time.monotonic()
        if now-started>1800:raise TimeoutError("Bounded native render proof exceeded 30 min")
        if pending:
            p=OUTPUT/pending
            u.RenderingLibrary.export_render_target(world,rt,str(OUTPUT),pending)
            assert p.is_file() and p.stat().st_size>1000,"Native capture PNG absent/empty"
            row["views"][-1]["frames"][STATES[state][0]].append({"file":pending,"sha256":digest(p),"t_s":now-started})
            pending=None;shot+=1;clock=now+.35
            if shot==4:
                shot=0;state+=1
                if state==len(STATES):
                    state=0;angle+=1
                    if angle==len(ANGLES):
                        idx+=1
                        if idx==len(DATA["specimens"]):close("CAPTURED_REVIEW_REQUIRED");return
                        select(idx);return
                    view()
                wind();clock=now+1.5
            return
        if now>=clock:pending=snapshot()
    except Exception:
        close("FAILED",traceback.format_exc())
try:
    # Fixed illumination, transparent/black scene background without moving water,
    # haze or extra trees. Deliberately not the final forest lighting qualification.
    sun=spawn(u.DirectionalLight,u.Vector(0,0,0),u.Rotator(pitch=-42,yaw=35,roll=0))
    sun.get_component_by_class(u.DirectionalLightComponent).set_intensity(50000.)
    fill=spawn(u.DirectionalLight,u.Vector(0,0,0),u.Rotator(pitch=-30,yaw=215,roll=0))
    fill.get_component_by_class(u.DirectionalLightComponent).set_intensity(8000.)
    camera=spawn(u.SceneCapture2D,u.Vector(0,0,0));cc=camera.get_editor_property("capture_component2d")
    cc.set_editor_property("projection_type",u.CameraProjectionMode.ORTHOGRAPHIC)
    cc.set_editor_property("capture_source",u.SceneCaptureSource.SCS_FINAL_COLOR_LDR)
    cc.set_editor_property("capture_every_frame",False);cc.set_editor_property("capture_on_movement",False)
    cc.set_editor_property("always_persist_rendering_state",True)
    rt=u.RenderingLibrary.create_render_target2d(world,WIDTH,HEIGHT,u.TextureRenderTargetFormat.RTF_RGBA8)
    cc.set_editor_property("texture_target",rt);assert rt
    ml.set_vector_parameter_value(world,mpc,"Wind Direction",u.LinearColor(1.,0.,0.,0.))
    ml.set_scalar_parameter_value(world,mpc,"Wind Speed",1.)
    rd=ml.get_vector_parameter_value(world,mpc,"Wind Direction")
    assert abs(rd.r-1.)<.0001 and abs(rd.g)<.0001 and abs(rd.b)<.0001
    assert abs(ml.get_scalar_parameter_value(world,mpc,"Wind Speed")-1.)<.0001
    report["fixed_wind_direction_rgba"]=[rd.r,rd.g,rd.b,rd.a]
    report["fixed_artist_wind_speed"]=1.
    report["original_artist_wind_tiling"]=original["Wind Tiling"]
    idx=0;pending=None;started=time.monotonic();select(idx)
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    handle=u.register_slate_post_tick_callback(tick)
except Exception:
    close("FAILED",traceback.format_exc())
