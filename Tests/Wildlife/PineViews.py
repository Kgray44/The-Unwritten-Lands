"""Unreal only. Unsaved body and rigid spruce on the measured local plane."""
import hashlib
import math
import os
from pathlib import Path
import runpy
import traceback
import unreal as u

HERE=Path(__file__).resolve().parent
study=runpy.run_path(str(HERE/'PineCrossing.py'))
spring=study['spring']
land=study['landing']
check=study['check']


def available():
    stop=os.getenv('UNWRITTEN_REVIEW_YIELD')
    check(stop and not Path(stop).exists(),'player priority')


def inspect():
    available()
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    flags=set(u.SystemLibrary.get_command_line().split())
    check(root==HERE.parents[1] and root.name.startswith('Fauna') and root.parent.name=='Tests' and
          not any((root/f).exists() for f in ('Source','.git','Content/UnwrittenLands/Worlds')) and
          {'-WildDraft','-PineWindfallReview','-OriginalStudy147','-unattended','-RenderOffscreen','-SaveToUserDir'}<=flags,
          'private project required')
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    check(world.get_path_name().startswith(('/Engine/Maps/Entry','/Temp/Untitled')),'empty level')
    out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()/'PineViews'
    out.mkdir()
    log=u.load_asset('/Game/UnwrittenLands/Verdant/Relics/SM_Blowdown_OverturnRib_Physical')
    check(log and log.get_num_lods()==4,'missing four-tier 3303 spruce')
    test,keep=study['stage']()
    get=test.get_editor_property
    body=get('author_body')
    check(not get('approved_for_brush_walk') and str(get('animal'))==study['LABEL'],'draft only')
    clips={str(role):clip for role,clip in get('reviewed_roles').items()}
    coat=runpy.run_path(str(HERE/'BrushWalkCoat.py'))['pine_coat'](test,study)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    def spawn(kind,xyz,yaw=0.,pitch=0.):
        return actors.spawn_actor_from_class(kind,u.Vector(*xyz),u.Rotator(roll=0.,pitch=pitch,yaw=yaw),transient=True)
    for yaw,pitch,intensity in ((30,-41,7.),(147,-30,4.),(255,-38,5.),(95,-8,2.5)):
        light=spawn(u.DirectionalLight,(0.,0.,500.),yaw,pitch).get_component_by_class(u.DirectionalLightComponent)
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_intensity(intensity)
    floor=spawn(u.StaticMeshActor,(325.,0.,-5.)).get_component_by_class(u.StaticMeshComponent)
    floor.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
    floor.set_world_scale3d(u.Vector(40.,40.,.1))
    floor.set_material(0,u.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
    matte=floor.create_dynamic_material_instance(0)
    matte.set_vector_parameter_value('Color',u.LinearColor(.13,.12,.086,1.))
    wood=spawn(u.StaticMeshActor,(0.,0.,0.)).get_component_by_class(u.StaticMeshComponent)
    wood.set_static_mesh(log)
    wood.set_forced_lod_model(1)
    actor=spawn(u.SkeletalMeshActor,(0.,0.,0.))
    mesh=actor.get_component_by_class(u.SkeletalMeshComponent)
    mesh.set_mobility(u.ComponentMobility.MOVABLE)
    mesh.set_skeletal_mesh_asset(body)
    mesh.set_animation_mode(u.AnimationMode.ANIMATION_SINGLE_NODE)
    mesh.set_update_animation_in_editor(True)
    check(mesh.get_material(0)==coat,'unbound coat')
    camera=spawn(u.SceneCapture2D,(326.,-112.,60.),90.,-8.)
    view=camera.get_component_by_class(u.SceneCaptureComponent2D)
    rt=u.RenderingLibrary.create_render_target2d(world,1280,720,u.TextureRenderTargetFormat.RTF_RGBA8)
    for k,v in [('texture_target',rt),('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR),
                ('capture_every_frame',False),('capture_on_movement',False),('fov_angle',39.)]:
        view.set_editor_property(k,v)
    u.log('PINE_VIEWS output='+str(out))
    for _ in range(150):
        yield
    samples=[(0,.0),(0,.72),(1,.35),(1,1.),(2,.58),(3,.31),(3,.78),(3,1.-1./96.),
             (4,0.),(4,1./(.128*240)),(4,1./24.),(4,1./(.128*24)),(5,.5)]
    if '-PineMotion' in flags:
        # One fixed clock including the release and running stance. The
        # side camera moves continuously instead of cutting at clip edges.
        samples=[]
        for i in range(96):
            t=i/60.
            for role,seconds in enumerate((land.FLIGHT_SECONDS,land.BRACE_SECONDS,*spring.DURATION)):
                if t<seconds:
                    samples.append((role,t/seconds))
                    break
                t-=seconds
        check(len(samples)==95,'changed crossing length')
    seen=set()
    for i,(idx,t) in enumerate(samples):
        role=study['ROLES'][idx]
        center,f,s,n=(land if idx<2 else spring).frame(role,t)
        xyz=land.sub(center,land.mul(n,6.4))
        rotation=u.MathLibrary.make_rotation_from_axes(u.Vector(*f),u.Vector(*s),u.Vector(*n))
        actor.set_actor_location_and_rotation(u.Vector(*xyz),rotation,False,True)
        mesh.set_animation_mode(u.AnimationMode.ANIMATION_BLUEPRINT)
        mesh.override_animation_data(clips[role],False,False,t,1.)
        check(abs(mesh.get_position()-t)<.001,'wrong pose')
        # Match the camera at every dry touchdown, including the brief compression.
        if idx==4 or idx==5 or (idx==3 and t>.97):
            focus=(392.,-81.,9.)
            yaw=47.
        elif idx in (1,2):
            focus=(318.,0.,48.)
            yaw=106.
        else:
            focus=land.add(center,(-4.,0.,3.))
            yaw=133. if idx==0 else 47.
        pitch=-7.
        if '-PineMotion' in flags:
            focus=(center[0]-4.,center[1],center[2]+4.)
            yaw=110.-38.*i/(len(samples)-1)
            pitch=-14.
        h=80.
        eye=(focus[0]-h*math.cos(math.radians(yaw)),focus[1]-h*math.sin(math.radians(yaw)),
             focus[2]-h*math.tan(math.radians(pitch)))
        camera.set_actor_location_and_rotation(u.Vector(*eye),u.Rotator(roll=0.,pitch=pitch,yaw=yaw),False,True)
        for _ in range(4 if len(samples)>20 else 8):
            yield
        view.capture_scene()
        yield
        name=f'{i:03}.png' if len(samples)>20 else f'{i:02}_{role}.png'
        u.RenderingLibrary.export_render_target(world,rt,str(out),name)
        data=(out/name).read_bytes()
        check(data[:8]==b'\x89PNG\r\n\x1a\n','capture failed')
        seen.add(hashlib.sha256(data).hexdigest())
        u.log(f'PINE_VIEW {name} role={role} t={t:.7f} centre={center}')
    check(len(seen)==len(samples),'repeated capture')
    u.log(f'PINE_VIEWS complete={len(seen)} resident=0')


def start():
    frames=inspect()
    def tick(delta):
        try:
            available()
            next(frames)
            return
        except StopIteration:
            pass
        except Exception:
            u.log_error(traceback.format_exc())
        u.unregister_slate_post_tick_callback(handle)
        u.EditorPythonScripting.set_keep_python_script_alive(False)
    handle=u.register_slate_post_tick_callback(tick)
    u.EditorPythonScripting.set_keep_python_script_alive(True)


start()
