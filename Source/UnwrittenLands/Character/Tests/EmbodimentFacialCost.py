"""Three seconds of the fitted head at the inspection lens in an unsaved PIE.
No shots, network, input playback, per-frame material reads or fixed time.
"""
import math
import time
import traceback

from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from EmbodimentFinish import desired_finish, fitted_head
from GenesisPlayer import player_launched

flags = {w.lower().strip('"') for w in u.SystemLibrary.get_command_line().split()}
portrait_override = desired_finish(u,flags)
expected = portrait_override or "M_BriarFace"
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+100
done = False
start = None
frames = -1


def finish(result):
    global done, deadline
    u.log("EMBODY_BENCH " + result)
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global start, done, frames, actor, pc, focus, lens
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
            raise RuntimeError("Close-up bench timeout")
        world = editor.get_game_world()
        if not world:
            return
        pawn = gs.get_player_character(world, 0)
        now = gs.get_time_seconds(world)
        if not pawn or not pawn.get_controller() or now < 1.7:
            return

        def cmd(s):
            u.SystemLibrary.execute_console_command(world, s, pc)

        if start is None:
            start, actor, pc = now, pawn, pawn.get_controller()
            coast = gs.get_actor_of_class(world, u.Island)
            coast.set_editor_property("transition_seconds", 3.)
            assert coast.select_face(1)
            pc.toggle_clean_view()
            yaw = pawn.get_actor_rotation().yaw+110.
            pawn.set_actor_rotation(u.Rotator(yaw=yaw), False)
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            mode = u.PropertyAccessChangeNotifyMode.NEVER
            arm.set_editor_property("socket_offset", u.Vector(), mode)
            arm.set_editor_property("target_arm_length", 84., mode)
            arm.set_editor_property("target_offset", u.Vector(0.,0.,58.), mode)
            pc.set_control_rotation(u.Rotator(yaw=yaw+188.))
            cmd("Input.+key RightMouseButton")
            lens = gs.get_player_camera_manager(world, 0)
            return
        if now-start < 5.:
            return
        if frames in (-1,180):
            assert pawn == actor and pc.get_view_target() == pawn
            wardrobe = pawn.get_component_by_class(u.ExplorerWardrobe)
            head = wardrobe.portrait
            swing = wardrobe.get_editor_property("turn_response")
            assert abs(swing-(.86 if "-explorerswing" in flags else 0.))<.0001
            if frames<0:
                u.log(f"EMBODY_SWING response={swing:.3f}")
                if "-explorerridge" in flags:
                    assert wardrobe.cloak.is_visible() and wardrobe.tunic.is_visible()
                    assert wardrobe.get_editor_property("tunic_contact")
                    asset = wardrobe.tunic.get_skinned_asset().get_name()
                    contact = "-notuniccontactstudy" not in flags
                    u.log(f"EMBODY_WOOL_COST tunic={asset} contact={int(contact)}")
            if expected in ("M_ChestnutFace","M_LarkFace"):
                enabled = "-explorerdrapehair" in flags
                gravity = wardrobe.get_editor_property("hair_gravity")
                assert abs(gravity-(.86 if enabled else 0.))<.0001
                assert wardrobe.get_editor_property("fit_hair_at_jaw")==enabled
                mat = head.get_material(0)
                full = "-explorerfullhair" in flags
                assert wardrobe.get_editor_property("simulate_hair_volume")==full
                assert mat.get_scalar_parameter_value("UseHairFlow")==float(full)
                assert mat.get_scalar_parameter_value("JawContact")==float(enabled)
                assert abs(mat.get_scalar_parameter_value("CombContrast")-.86)<.001
                if frames<0:
                    u.log(f"EMBODY_LOCKS enabled={int(full)}")
                    u.log(f"EMBODY_DRAPE gravity={gravity:.3f} jaw={int(enabled)}")
            else:
                assert "-explorerdrapehair" not in flags and "-explorerfullhair" not in flags
            assert head.is_visible() and head.get_editor_property("static_mesh").get_name() == fitted_head(flags)
            assert head.get_material(0).get_editor_property("parent").get_name() == expected
            assert abs(pawn.get_component_by_class(u.CameraComponent).get_editor_property("field_of_view")-45.) < .1
            offset = lens.get_camera_location()-pawn.get_actor_location()
            # TargetOffset is relative to the arm attachment. In this rig
            # that root sits 8.49 cm above the capsule's origin.
            root = pawn.get_component_by_class(u.SpringArmComponent).get_world_location()
            base_z = root.z-pawn.get_actor_location().z
            assert abs(base_z-8.49) < .2, base_z
            assert abs(offset.z-base_z-58.) < .2 and abs(math.hypot(offset.x,offset.y)-84.) < .2, offset
            if frames < 0:
                focus = offset
                u.log(f"EMBODY_LENS fit={expected} offset={offset}")
                cmd("CsvProfile START")
            else:
                cmd("CsvProfile STOP")
                assert (offset-focus).length() < .2
        if frames == 220:
            finish(f"PASS copies=1 portrait={fitted_head(flags)} finish={expected} FOV=45 distance_cm=84")
            return
        frames += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


if "-unattended" not in flags:
    raise RuntimeError("Requires a separate unattended editor")
if (not {"-explorerbriar", "-exploreroutfit", "-explorerstride", "-explorerexpression", "-embodiment",
         "-waymarktest", "-facecontrols", "-csvgpustats", "-portraitcost", "-renderoffscreen"} <= flags or
        flags & {"-companiontest", "-pairaudit", "-explorershots", "-checkexplorermantle",
                 "-benchmark", "-usefixedtimestep", "-deterministic"} or
        any(f.startswith(("-fps=", "-fixedfps=")) for f in flags)):
    u.SystemLibrary.quit_editor()
    raise RuntimeError("Use an isolated real-time close-up without shots")
handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
