"""Check a local settings preview in the disposable course, without input changes."""
import unreal as u

opts = u.SystemLibrary.get_command_line().split()
assert "-ExplorerCourse" in opts and "-unattended" in opts
first = None
last = -1
view = None


def check(dt):
    global first, last, view
    world = course.editor.get_game_world()
    if not world or course.done or not course.route:
        return
    pawn = course.route.pawn
    pc = pawn.get_controller()
    try:
        if first is None:
            first = u.GameplayStatics.get_time_seconds(world)
        t = u.GameplayStatics.get_time_seconds(world)-first
        if t < 1.15:
            return
        if view is None:
            # This standalone editor owns exactly one PIE player. UE hides
            # the BlueprintInternalUseOnly lookup from Python.
            views = [x for x in u.ObjectIterator(u.ExplorerFraming) if isinstance(x.get_outer(), u.LocalPlayer)]
            assert len(views) == 1, len(views)
            view = views[0]
        arm = pawn.get_component_by_class(u.SpringArmComponent)
        stage = min(int((t-1.15)/.45), 3)
        if stage != last:
            last = stage
            if stage == 0:
                view.reset_framing()
                view.follow(pawn, 325, u.Vector(), False, dt)
                view.preview_framing(390, 30, False)
            elif stage == 1:
                assert abs(arm.get_editor_property("target_arm_length")-390) < 2
                assert abs(arm.get_editor_property("socket_offset").y-30) < 2
                view.preview_framing(425, -72, True)
            elif stage == 2:
                assert arm.get_editor_property("target_arm_length") == 425
                assert arm.get_editor_property("socket_offset").y == -55
                near = view.follow(pawn, 325, u.Vector(), True, dt)
                assert near.arm_length == 0 and near.socket_offset.z == 64
                view.reset_framing()
            else:
                assert arm.get_editor_property("target_arm_length") == 325
                assert abs(arm.get_editor_property("socket_offset").y) < .01
                u.log("EMBODY_FRAMING PASS local easing, shoulder swap, reduction, first person, reset")
                u.unregister_slate_post_tick_callback(handle)
                return
        # Emulate only Core's proposed two-line arm adapter in test PIE.
        frame = view.follow(pawn, 325, u.Vector(), False, dt)
        arm.set_editor_property("target_arm_length", frame.arm_length, u.PropertyAccessChangeNotifyMode.NEVER)
        arm.set_editor_property("socket_offset", frame.socket_offset, u.PropertyAccessChangeNotifyMode.NEVER)
    except Exception:
        import traceback
        u.log_error(traceback.format_exc())
        u.unregister_slate_post_tick_callback(handle)
        u.log("EMBODY_FRAMING FAIL")


from pathlib import Path
import sys
sys.path.insert(0, str(Path(u.Paths.project_dir()).resolve()/"Source/UnwrittenLands/Character/Tests"))
import EmbodimentCourse as course
handle = u.register_slate_post_tick_callback(check)
