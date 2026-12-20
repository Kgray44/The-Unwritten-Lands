"""Private UE 5.9 swim review against a two-tone waterline gauge."""
import hashlib
import math
from pathlib import Path
import runpy
import struct
import traceback
import unreal as u

here=Path(__file__).resolve().parent
study=runpy.run_path(str(here/'BeaverReach.py'))
check=study['check']
available=study['checkpoint']


def inspect():
    available()
    flags=set(u.SystemLibrary.get_command_line().split())
    check('-BeaverSide' in flags,'side review switch')
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    check(world and world.get_path_name().startswith(('/Engine/Maps/Entry','/Temp/Untitled')),
          'empty review level required')
    draft=study['stage']()
    get=draft.get_editor_property
    check(not get('approved_for_brush_walk') and get('source_digest')==study['coat' if '-BeaverCoat' in flags else 'pin'],'review body only')
    clips={str(key):clip for key,clip in get('reviewed_roles').items()}
    out=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()/'BeaverViews'
    out.mkdir()
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    def spawn(kind,xyz,yaw=0.,pitch=0.,roll=0.):
        actor=actors.spawn_actor_from_class(kind,u.Vector(*xyz),
              u.Rotator(roll=roll,pitch=pitch,yaw=yaw),transient=True)
        check(actor,'spawn failed')
        return actor
    for yaw,pitch,power in ((28.,-35.,8.),(155.,-41.,3.),(-62.,-15.,2.)):
        lamp=spawn(u.DirectionalLight,(0.,0.,350.),yaw,pitch).get_component_by_class(u.DirectionalLightComponent)
        lamp.set_mobility(u.ComponentMobility.MOVABLE)
        lamp.set_intensity(power)

    def gauge(z,tint):
        wall=spawn(u.StaticMeshActor,(72.,0.,z)).get_component_by_class(u.StaticMeshComponent)
        wall.set_static_mesh(u.load_asset('/Engine/BasicShapes/Cube'))
        wall.set_world_scale3d(u.Vector(.02,6.,2.))
        wall.set_cast_shadow(False)
        wall.set_material(0,u.load_asset('/Engine/BasicShapes/BasicShapeMaterial'))
        color=wall.create_dynamic_material_instance(0)
        color.set_vector_parameter_value('Color',u.LinearColor(*tint))
        return color
    # The dividing line is level with the camera axis through z=0. It is
    # a reference behind the body, with no water simulation or occlusion.
    markers=[gauge(100.,(.48,.46,.38,1.)),gauge(-100.,(.082,.17,.19,1.))]
    body=spawn(u.SkeletalMeshActor,(0.,0.,-34.),roll=-6.)
    comp=body.get_component_by_class(u.SkeletalMeshComponent)
    comp.set_mobility(u.ComponentMobility.MOVABLE)
    comp.set_skeletal_mesh_asset(get('author_body'))
    comp.set_animation_mode(u.AnimationMode.ANIMATION_SINGLE_NODE)
    comp.set_update_animation_in_editor(True)
    check(comp.get_material(0) and len(markers)==2,'missing surface')
    check(abs(body.get_actor_right_vector().z-math.sin(math.radians(6.)))<.0001,'pitch sign')
    camera=spawn(u.SceneCapture2D,(-193.,-6.,0.))
    view=camera.get_component_by_class(u.SceneCaptureComponent2D)
    rt=u.RenderingLibrary.create_render_target2d(world,1280,720,u.TextureRenderTargetFormat.RTF_RGBA8)
    for k,v in [('texture_target',rt),('capture_source',u.SceneCaptureSource.SCS_FINAL_COLOR_LDR),
                ('capture_every_frame',False),('capture_on_movement',False),('fov_angle',39.)]:
        view.set_editor_property(k,v)
    for _ in range(160):
        yield
    for role,depth,step in [('PaddleShoal',34.,1),('PaddleSurface',37.,4)]:
        body.set_actor_location(u.Vector(0.,0.,-depth),False,True)
        seen=set()
        for i in range(0,48,step):
            t=i/50.
            comp.set_animation_mode(u.AnimationMode.ANIMATION_BLUEPRINT)
            comp.override_animation_data(clips[role],False,False,t,1.)
            check(abs(comp.get_position()-t)<.001,'pose time')
            for _ in range(6):
                yield
            view.capture_scene()
            yield
            name=f'{role}-{i:02}.png'
            u.RenderingLibrary.export_render_target(world,rt,str(out),name)
            data=(out/name).read_bytes()
            check(data[:8]==b'\x89PNG\r\n\x1a\n','missing image')
            # The exporter may leave extra bytes after the last PNG chunk.
            end=8
            while True:
                size,kind=struct.unpack_from('>I4s',data,end)
                end+=size+12
                check(end<=len(data),'invalid chunk size')
                if kind==b'IEND':
                    break
            seen.add(hashlib.sha256(data[:end]).hexdigest())
        check(len(seen)==48//step,'repeated frames')
        u.log(f'BEAVER_SIDE role={role} frames={len(seen)} depth_cm={depth} pitch_deg=6')
    u.log('BEAVER_VIEWS complete=60 world=0')


def start():
    frames=inspect()
    def tick(dt):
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
