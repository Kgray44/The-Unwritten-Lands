"""A continuous in-engine close-up using the gameplay inspection camera.
Unattended editor only. Use -benchmark -fps=24 and a leased review window.
"""
import math
import time
import traceback

from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from EmbodimentFinish import ADAPTIVE, desired_finish, fitted_head, fitting_color
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().lower().split()
portrait_override = desired_finish(u,args)
still = "-hairreststudy" in args
low = "-hairlowstudy" in args
# AIsland.SelectFace is called directly on the solo authority. FaceControls
# only enables keyboard shortcuts and is unnecessary for the camera take.
required = ("-unattended", "-renderoffscreen", "-waymarktest", "-embodiment",
            "-exploreroutfit", "-explorerexpression",
            "-benchmark", "-fps=24", "-explorershots")
missing = [flag for flag in required if flag not in args]
if missing:
    if "-unattended" in args:
        u.SystemLibrary.quit_editor()
    raise RuntimeError("Missing reel arguments " + ", ".join(missing))
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+150
done = False
start = None
index = -72
samples = []


def finish(result):
    global deadline, done
    u.log("EMBODY_FILM " + result)
    done = True
    deadline = time.monotonic()+10
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def ease(x):
    t = min(1., max(0., x))
    return t*t*(3.-2.*t)


def tick(dt):
    global done, start, first, arm, coast, yaw, index, last, original_face
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() > deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic() > deadline:
            raise RuntimeError("Portrait shoot timeout")
        world = editor.get_game_world()
        if not world:
            return
        pawn = gs.get_player_character(world, 0)
        now = gs.get_time_seconds(world)
        if not pawn or not pawn.get_controller() or now < 1.7:
            return
        pc = pawn.get_controller()
        wardrobe = pawn.get_component_by_class(u.ExplorerWardrobe)
        expression = pawn.get_component_by_class(u.ExplorerExpression)
        assert wardrobe and wardrobe.portrait and wardrobe.cloak and expression

        def cmd(s):
            u.SystemLibrary.execute_console_command(world, s, pc)

        mode = u.PropertyAccessChangeNotifyMode.NEVER
        if start is None:
            if still or low:
                assert portrait_override=="M_LarkFace" and "-turnreel" in args
            if portrait_override=="M_LarkFace":
                # A private, transient control on the same material and mesh.
                # The input solve and uploads continue unchanged for comparison.
                face = wardrobe.portrait.get_material(0)
                assert face.get_scalar_parameter_value("LayerMotion")==1.
                if still:
                    face.set_scalar_parameter_value("LayerMotion",0.)
                wardrobe.portrait.set_forced_lod_model(2 if low else 1)
            if portrait_override:
                assert wardrobe.portrait.get_editor_property("static_mesh").get_name()==fitted_head(args)
                assert wardrobe.portrait.get_material(0).get_editor_property("parent").get_name() == portrait_override
            if "-lindensheencontrol" in args:
                assert portrait_override=="M_LindenFace"
                # Change only this pawn's surface. Keep the temple inset,
                # the mesh, the weather clock and every spring unchanged.
                wardrobe.portrait.get_material(0).set_scalar_parameter_value("LockDiffusion",0.)
            if portrait_override in ("M_ChestnutFace","M_LarkFace"):
                contrast = wardrobe.portrait.get_material(0).get_scalar_parameter_value("CombContrast")
                assert abs(contrast-.86)<.001
                u.log(f"EMBODY_COMB contrast={contrast:.3f}")
            if portrait_override in ("M_SableFace","M_SmileFace","M_ChestnutFace","M_LarkFace"):
                mat = wardrobe.portrait.get_material(0)
                flat = "-sablecontrol" in args
                if flat:
                    mat.set_scalar_parameter_value("FiberDepth",0.)
                depth = mat.get_scalar_parameter_value("FiberDepth")
                assert abs(depth-(0. if flat else 1.2))<.001
                u.log(f"EMBODY_FIBER depth={depth:.3f}")
            start, first, last = now, pawn, now
            coast = gs.get_actor_of_class(world, u.Island)
            coast.set_editor_property("transition_seconds", 3.)
            assert coast.select_face(1)
            pc.toggle_clean_view()
            yaw = pawn.get_actor_rotation().yaw+110.
            pawn.set_actor_rotation(u.Rotator(yaw=yaw), False)
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            arm.set_editor_property("socket_offset", u.Vector(0, 0, 0), mode)
            cmd("Input.+key RightMouseButton")
            cmd("r.ScreenPercentage 135")
        assert first == pawn
        if "-smilereel" in args:
            assert portrait_override=="M_SmileFace" and "-explorerbody" in args
            face = wardrobe.portrait.get_material(0)
            control = "-smilecontrol" in args
            if index==-72:
                original_face = face
                assert abs(face.get_scalar_parameter_value("SmileLiftCm")-.08)<.0001
                if control:
                    face.set_scalar_parameter_value("SmileLiftCm",0.)
            if index==-60:
                cmd("Wanderer detail")
            if index==18:
                cmd("Wanderer pose")
            if index>=0:
                assert abs(now-last-1./24.)<.003
                assert pc.get_view_target()==pawn and abs(arm.get_editor_property("target_arm_length")-69.)<.01
                fov = pawn.get_component_by_class(u.CameraComponent).get_editor_property("field_of_view")
                assert abs(fov-45.)<.01 and original_face==face
                assert abs(wardrobe.convergence_degrees-math.degrees(math.atan(3.046/69.)))<.01
                lift = face.get_scalar_parameter_value("SmileLiftCm")
                assert abs(lift-(0. if control else .08))<.0001
                drive = face.get_vector_parameter_value("FaceMotion")
                assert abs(wardrobe.greeting_smile-drive.g)<.001
                if index==192:
                    assert len(samples)==192 and abs(now-start-11.)<.004
                    assert expression.can_express() and max(samples[:18])<.02
                    assert min(samples[48:140])>.96 and max(samples[-12:])<.04
                    cmd("Input.-key RightMouseButton")
                    cmd("Wanderer follow")
                    assert arm.get_editor_property("target_arm_length")>140.
                    finish(f"PASS smile frames=192 elapsed=8.000 lift={lift:.3f}")
                    return
                if 18<=index<159:
                    assert expression.expression.gesture==u.ExplorerGesture.PORTRAIT
                    assert expression.expression.partner is None
                phase = (now+face.get_vector_parameter_value("Gaze").b)%13.7
                samples.append(drive.g)
                u.log(f"EMBODY_SMILE frame={index} phase={phase:.4f} weight={drive.g:.4f} "
                      f"squint={drive.r:.4f} fov={fov:.2f} lift={lift:.3f}")
                cmd("Shot")
            last = now
            index += 1
            return
        # Twice on the same cloth, with and without rotational inertia.
        # Use real Look gestures. The camera returns to its original heading
        # before rendering this frame, leaving the gesture's accepted aim.
        turning = "-turnreel" in args
        tilt = "-tiltreel" in args
        full = "-explorerfullhair" in args
        if tilt or full or "-explorerdrapehair" in args:
            assert turning and portrait_override in ("M_ChestnutFace","M_LarkFace")
            enabled = full or "-explorerdrapehair" in args
            gravity = wardrobe.get_editor_property("hair_gravity")
            assert abs(gravity-(.86 if enabled else 0.))<.001
            assert wardrobe.get_editor_property("fit_hair_at_jaw")==enabled
            assert wardrobe.portrait.get_material(0).get_scalar_parameter_value("JawContact")==float(enabled)
        if turning:
            assert portrait_override in ("M_SmileFace","M_ChestnutFace","M_LarkFace") and fitted_head(args) in ("SM_WrenFace","SM_LarkFace","SM_FinchFace")
            if index == -72:
                original_face = wardrobe.portrait.get_material(0)
            assert original_face == wardrobe.portrait.get_material(0)
            if "-explorersienna" in args:
                ref = tuple(((c/255.+.055)/1.055)**2.4 for c in (153,111,84))
                for key,rgb in (("SkinTone",ref),("IrisColor",(.062,.048,.023)),
                                ("HairColor",(.033,.016,.009))):
                    value = fitting_color(original_face,key)
                    assert max(abs(getattr(value,k)-v) for k,v in zip("rgb",rgb))<.0001,key
                if index in (0,156,311):
                    u.log(f"EMBODY_SIENNA film={index} skin=996f54 hazel and chestnut")
            gain = wardrobe.get_editor_property("turn_response")
            assert abs(gain-(.86 if "-explorerswing" in args else 0.))<.0001
            if index in (12,125):
                upward = 26. if index==12 else -25.
                pc.set_control_rotation(u.Rotator(yaw=yaw+(52. if index==12 else -48.),pitch=upward if tilt else 4.))
                assert expression.perform_gesture(pc,u.ExplorerGesture.LOOK)
                assert expression.expression.gesture==u.ExplorerGesture.LOOK
        if index == 56:
            assert coast.select_face(3)
        if not turning and index == 102:
            pc.set_control_rotation(u.Rotator(yaw=yaw+19., pitch=7.))
            assert expression.perform_gesture(pc, u.ExplorerGesture.LOOK)
        if index == 207:
            assert coast.select_face(1)
        if index >= 312:
            assert len(samples) == 312
            assert samples[0] < .05 and max(samples) > .5 and samples[-1] < max(samples)
            finish(f"PASS frames={len(samples)} elapsed={now-start-3.:.3f} wet_peak={max(samples):.3f}")
            return
        t = index/24.
        # Pull in, cross the eyeline and drift toward the windward cheek.
        pan = ease((t+.6)/7.)
        retreat = ease((t-6.4)/7.1)
        angle = yaw+158.+44.*pan-55.*retreat
        distance = 126.-42.*pan+54.*retreat
        height = 56.+2.3*pan-4.6*retreat
        if turning:
            angle, distance, height = yaw+180., 92., 58.
        arm.set_editor_property("target_arm_length", distance, mode)
        arm.set_editor_property("target_offset", u.Vector(0, 0, height), mode)
        pc.set_control_rotation(u.Rotator(yaw=angle))
        if index >= 0:
            step = now-last
            if abs(step-1./24.) > .003:
                raise RuntimeError(f"Review requires a fixed clock, step={step}")
            wet = wardrobe.hair_wetness
            shift = wardrobe.hair_drift.length()
            assert math.isfinite(shift) and shift <= 2.501
            if turning:
                pose = wardrobe.portrait.get_world_rotation()
                # MID vectors are in world cm. Use the facing axis that
                # drove this particular material update, not camera yaw.
                front = original_face.get_vector_parameter_value("Facing")
                assert math.hypot(front.r,front.g)>.7
                facing = math.degrees(math.atan2(front.g,front.r))
                values = []
                for pin in ("TempleL","TempleR","HairDrift"):
                    v = original_face.get_vector_parameter_value(pin)
                    values.extend([v.r,v.g,v.b])
                    assert math.sqrt(v.r*v.r+v.g*v.g+v.b*v.b)<=2.501
                assert abs(shift-math.sqrt(sum(x*x for x in values[-3:])))<.0001
                if portrait_override=="M_LarkFace" and index in (0,24,139,172,311):
                    level_index = wardrobe.portrait.get_editor_property("forced_lod_model")-1
                    motion = original_face.get_scalar_parameter_value("LayerMotion")
                    assert level_index==int(low) and motion==float(not still)
                    u.log(f"EMBODY_SURFACE frame={index} lod={level_index} motion={motion:.1f}")
                if full and index in (0,15,24,33,47,65,110,139,156,172,212,245,276,311):
                    from EmbodimentHairField import record
                    record(u,wardrobe,index)
                if tilt:
                    up = wardrobe.portrait.get_up_vector()
                    u.log(f"EMBODY_TILT i={index} gravity={gravity:.3f} contact={int(enabled)} "
                          f"up={up.x:.6f},{up.y:.6f},{up.z:.6f}")
                data = ",".join(f"{s:.6f}" for s in values)
                assert pc.get_view_target()==first
                u.log(f"EMBODY_TURN i={index} gain={gain:.2f} world_yaw={facing:.4f} pitch={pose.pitch:.4f} "
                      f"wet={wet:.6f} tips={data}")
            samples.append(wet)
            if index % 24 == 0:
                if portrait_override in ("M_LindenFace", *ADAPTIVE):
                    face = wardrobe.portrait.get_material(0)
                    inset = face.get_scalar_parameter_value("TempleInsetCm")
                    diffusion = face.get_scalar_parameter_value("LockDiffusion")
                    assert abs(inset-.52)<.001 and diffusion==float("-lindensheencontrol" not in args)
                    u.log(f"EMBODY_FINISH frame={index} inset={inset:.3f} diffusion={diffusion:.3f}")
                fov = pawn.get_component_by_class(u.CameraComponent).get_editor_property("field_of_view")
                u.log(f"EMBODY_REEL frame={index} wet={wet:.3f} drift={shift:.3f} fov={fov:.1f}")
                assert abs(fov-45.) < 1.
            cmd("Shot")
        index += 1
        last = now
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
