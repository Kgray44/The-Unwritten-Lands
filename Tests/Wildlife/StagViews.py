"""Offscreen UE review of both reductions. All actors are transient."""
import hashlib
import os
from pathlib import Path
import traceback
import unreal as u


def require(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def available():
    stop = os.getenv("UNWRITTEN_REVIEW_YIELD")
    require(stop and not Path(stop).exists(), "machine requested")


def review():
    available()
    root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    flags = set(u.SystemLibrary.get_command_line().split())
    require(root.name.startswith("Fauna") and root.parent.name == "Tests" and
            not any((root/f).exists() for f in ("Source", ".git", "Content/UnwrittenLands/Worlds"))
            and {"-WildDraft", "-ReviewCoastal", "-unattended", "-RenderOffscreen", "-SaveToUserDir"} <= flags,
            "private project required")
    world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    require(world.get_path_name().startswith(("/Engine/Maps/Entry", "/Temp/Untitled")), "empty level")
    out = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()/"StagViews"
    out.mkdir()
    folder = "/Game/UnwrittenLands/Wildlife/Staging/Coastal146/"
    data = u.load_asset(folder+"DA_CoastalStag")
    get = data.get_editor_property
    require(not get("approved_for_play") and not get("approved_for_trial"), "draft only")
    body = get("body")
    require(body.get_path_name() == folder+"SK_CoastalReduced.SK_CoastalReduced", "wrong reduction")
    actors = u.get_editor_subsystem(u.EditorActorSubsystem)
    def spawn(kind, xyz, yaw=0., pitch=0.):
        return actors.spawn_actor_from_class(kind, u.Vector(*xyz), u.Rotator(roll=0.,pitch=pitch,yaw=yaw), transient=True)
    for yaw, pitch, intensity in ((-40,-43,8.),(138,-22,4.),(210,-12,2.5)):
        light = spawn(u.DirectionalLight, (0.,0.,500.), yaw, pitch).get_component_by_class(u.DirectionalLightComponent)
        light.set_mobility(u.ComponentMobility.MOVABLE)
        light.set_intensity(intensity)
    floor = spawn(u.StaticMeshActor, (0.,0.,-5.)).get_component_by_class(u.StaticMeshComponent)
    floor.set_static_mesh(u.load_asset("/Engine/BasicShapes/Cube"))
    floor.set_world_scale3d(u.Vector(40.,40.,.1))
    actor = spawn(u.SkeletalMeshActor, (0.,0.,0.))
    mesh = actor.get_component_by_class(u.SkeletalMeshComponent)
    mesh.set_skeletal_mesh_asset(body)
    mesh.set_animation_mode(u.AnimationMode.ANIMATION_SINGLE_NODE)
    mesh.set_update_animation_in_editor(True)
    camera = spawn(u.SceneCapture2D, (518.,-18.,155.), 180., -5.)
    view = camera.get_component_by_class(u.SceneCaptureComponent2D)
    rt = u.RenderingLibrary.create_render_target2d(world,1280,720,u.TextureRenderTargetFormat.RTF_RGBA8)
    for name, val in (("texture_target",rt),("capture_source",u.SceneCaptureSource.SCS_FINAL_COLOR_LDR),
                      ("capture_every_frame",False),("capture_on_movement",False),("fov_angle",58.)):
        view.set_editor_property(name,val)
    u.log("STAG_VIEWS output="+str(out))
    for _ in range(120):
        yield
    u.SystemLibrary.execute_console_command(world, "Genesis.CheckCoastalLods Coastal146")
    seen = set()
    for clip, t in (("rest",.0),("watch",1.5),("browse",1.8),("walk",.25),("flight",.16)):
        for level in (1,2):
            mesh.set_forced_lod(level)
            # Force a mode transition so UE reinitializes the single node at the saved time.
            mesh.set_animation_mode(u.AnimationMode.ANIMATION_BLUEPRINT)
            mesh.override_animation_data(get(clip),False,False,t,1.)
            u.log(f"STAG_POSE action={clip} time={mesh.get_position()} forced={mesh.get_forced_lod()}")
            require(abs(mesh.get_position()-t)<.001 and mesh.get_forced_lod()==level, "wrong pose")
            for _ in range(6):
                yield
            view.capture_scene()
            yield
            name = clip+str(level-1)+".png"
            u.RenderingLibrary.export_render_target(world,rt,str(out),name)
            require((out/name).read_bytes()[:8]==b"\x89PNG\r\n\x1a\n", "missing image "+name)
            seen.add(hashlib.sha256((out/name).read_bytes()).digest())
            u.log(f"STAG_VIEW action={clip} time={t} forced={level} image={name}")
    require(len(seen)==10, "repeated views")
    u.log("STAG_VIEWS complete=10")


def start():
    frames = review()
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
    handle = u.register_slate_post_tick_callback(tick)
    u.EditorPythonScripting.set_keep_python_script_alive(True)


start()
