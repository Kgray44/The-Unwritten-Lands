"""Dedicated, quiet Windward PIE. Native CsvProfiler rows only, no screenshots."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-unattended","-WaymarkTest","-FieldTiming","-csvGpuStats"} <= args
assert not (args & {"-benchmark","-FieldEvidence","-FieldFaces","-FieldOptics","-UseFixedTimeStep"})
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+115
done = recording = False
steps = None
due = 0.


def finish(result):
    global deadline,done,recording
    if recording:
        world = editor.get_game_world()
        if world:
            u.SystemLibrary.execute_console_command(world,"CsvProfile STOP",gs.get_player_controller(world,0))
        recording = False
    u.log("FIELD_TIMING "+result)
    done = True
    deadline = time.monotonic()+6
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def route(world,pawn,pc):
    global recording
    kit = pawn.get_component_by_class(u.FieldCamera)
    assert bool(kit)==("-FieldCamera" in args)
    assert not kit or "-FieldEdges" in args
    def command(text):
        u.SystemLibrary.execute_console_command(world,text,pc)
    def tap(key):
        command("FieldCamera.TestKey +"+key)
        yield .09
        command("FieldCamera.TestKey -"+key)
        yield .7
    normal = None
    def window(label,phase):
        nonlocal normal
        global recording
        assert not kit or kit.camera_phase()==phase
        assert pawn.get_velocity().length()<1
        start = pawn.get_actor_location()
        fov = gs.get_player_camera_manager(world,0).get_fov_angle()
        if normal is None:
            normal = fov
        assert abs(fov-(39.598 if phase==4 else normal))<.2
        u.log(f"FIELD_TIMING begin={label} fov={fov:.3f} position={start}")
        command("CsvProfile START")
        recording = True
        yield 6.
        command("CsvProfile STOP")
        recording = False
        assert abs(gs.get_player_camera_manager(world,0).get_fov_angle()-fov)<.2
        assert (pawn.get_actor_location()-start).length()<1.
        assert not kit or (kit.camera_phase()==phase and kit.verified_prints==0)
        u.log(f"FIELD_TIMING end={label}")
        yield 2.
    yield 9.
    yield from window("stowed" if kit else "baseline",0)
    if kit:
        yield from tap("C")
        yield 2.
        yield from window("held",2)
        yield from tap("RightMouseButton")
        yield 2.
        yield from window("finder",4)
        yield from tap("C")
        yield 2.
        yield from window("restored",0)


def tick(dt):
    global steps,due
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic()<deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        if steps is None:
            steps = route(world,pawn,pawn.get_controller())
        now = gs.get_time_seconds(world)
        if now>=due:
            due = now+next(steps)
    except StopIteration:
        finish("PASS")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
