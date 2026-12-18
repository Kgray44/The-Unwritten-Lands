"""Fitted solo PIE. Check comfort motion, airborne look, rapid travel and reduced motion."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze", "-GazeProbe", "-GazeMotion", "-unattended", "-WaymarkTest",
        "-benchmark", "-fps=60"} <= args
assert "-ExplorerCourse" not in args
gs = u.GameplayStatics
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
done = False
deadline = time.monotonic()+115
first = None
frame = -20
samples = []
last_time = None


def finish(state):
    global done, deadline
    done = True
    u.log(f"GAZE_MOTION_ROUTE {state} frame={frame}")
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def verify():
    def phase(start, end, col):
        return [r[col] for r in samples[start:end]]
    def extent(start, end):
        z = phase(start, end, 0)
        return max(z)-min(z)
    u.log(f"GAZE_SAMPLE_RANGES idle={extent(38,192):.3f} lift={extent(315,417):.3f} "
          f"reduced={extent(447,528):.3f} launch={max(phase(266,310,3)):.1f} "
          f"eye={samples[38]} sprint={samples[604]} rest={samples[760]}")
    assert extent(38, 192) > .12
    assert max(phase(266, 310, 3)) > 740
    assert not all(phase(315, 360, 2)) and all(phase(402, 417, 2))
    assert all(phase(38, 429, 4)) and all(abs(x-76.) < .15 for x in phase(38, 429, 1))
    assert max(abs(z-64.) for z in phase(38, 429, 0)) < 7.25
    reduced = samples[447:528]
    drift = max(math.dist((row[5],row[6],row[0]),(30.,0.,64.)) for row in reduced)
    u.log(f"GAZE_REDUCED samples={len(reduced)} max_xyz_cm={drift:.5f} "
          f"min_speed={min(row[3] for row in reduced):.1f} airborne={sum(not row[2] for row in reduced)}")
    assert drift < .05 and all(row[4] and abs(row[1]-76.) < .15 for row in reduced)
    assert max(phase(206,250,6))-min(phase(206,250,6)) > .3
    assert [i for i in range(2,545) if not samples[i][2] and samples[i-1][2]] == [
        next(t for t in range(start,start+10) if not samples[t][2]) for start in (312,460)]
    assert not all(phase(471, 505, 2))
    for begin, end, minimum in ((315, 383, 700.), (470, 544, 370.)):
        touchdown = next(t for t in range(begin+1,end) if samples[t][2] and not samples[t-1][2])
        assert samples[touchdown][3] > minimum, (touchdown,samples[touchdown])
    assert max(phase(565, 580, 3)) > 370
    assert not any(phase(599, 610, 4)) and all(phase(641, 655, 4))
    assert max(phase(593, 660, 3)) > 740
    assert min(phase(598, 660, 3)) > 350
    peak = max(phase(596, 610, 1))
    u.log(f"GAZE_WIDE baseline=110 requested=4 peak={peak:.3f} settled={samples[760][1]:.3f}")
    assert 113. < peak <= 114.01
    assert max(abs(val-110.) for val in phase(752, 780, 1)) < .1
    u.log(f"GAZE_EYE idleRange={extent(38,192):.3f} flightRange={extent(315,417):.3f} "
          f"reducedRange={extent(447,528):.3f} peakSpeed={max(phase(0,780,3)):.1f}")


def tick(dt):
    global frame, first, finder_start, last_time
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic() < deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world) < 1.:
            return
        # Skip Slate duplicates without reapplying inputs or counting a still
        # frame. Before the finder opens require every simulation step.
        now = gs.get_time_seconds(world)
        if now==last_time:
            return
        if last_time is not None and frame<=827:
            assert abs(now-last_time-1./60.)<.0002, (frame, now-last_time)
        last_time = now
        pawn = gs.get_player_character(world,0)
        if not first:
            if not pawn or not pawn.character_movement.is_moving_on_ground():
                return
            first = pawn
        pc = pawn.get_controller()
        cam = gs.get_player_camera_manager(world,0)
        assert pawn == first and pc and pc.get_view_target()==pawn
        def cmd(message):
            u.SystemLibrary.execute_console_command(world, message, pc)
        if frame == -20:
            cmd("FreeGaze.Check motion")
            pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-6.))
        # Release in the air. Keeping a forced zero through another key
        # release can re-trigger a jump after the first landing.
        if frame in (326,474):
            cmd("Input.-key SpaceBar")
        if frame >= 0:
            gear = pawn.get_component_by_class(u.ExplorerGear)
            eye = cam.get_camera_location()-pawn.get_actor_location()
            speed = pawn.get_velocity()
            assert math.isfinite(eye.length()) and abs(cam.get_camera_rotation().roll)<.1
            samples.append((eye.z,cam.get_fov_angle(),pawn.character_movement.is_moving_on_ground(),
                            math.hypot(speed.x,speed.y),bool(gear.near_body),eye.x,eye.y))
            if frame in (0,566,610,668,675,685):
                pc.toggle_view()
            if frame in (195,256,312,316,383,396,405,425,439,460,464,544,553,585,696,705,730):
                key = {195:"+W",256:"+LeftShift",312:"+SpaceBar",316:"+SpaceBar 0",
                       383:"-LeftShift",396:"-W",405:"+D",425:"-D",439:"+W",
                       460:"+SpaceBar",464:"+SpaceBar 0",544:"-W",553:"+W",585:"+LeftShift",
                       696:"-LeftShift",705:"-W",730:"-MouseX"}[frame]
                cmd("Input."+key[0]+"key "+key[1:])
            if frame in (435,550):
                cmd("FreeGaze.Check "+("reduce" if frame==435 else "resume"))
            if frame == 563:
                pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-6.))
            if frame == 710:
                cmd("Input.+key MouseX 7")
            if frame == 780:
                verify()
                cmd("Input.+key W")
                cmd("Input.+key LeftShift")
            if frame == 827:
                assert not gear.near_body and samples[frame][3] > 730 and samples[frame][1] > 113
                finder_start = gs.get_time_seconds(world)
                cmd("FreeGaze.Check finder")
            if 828 <= frame <= 842:
                # The finder resumes simulation while sprint speed falls off.
                assert abs(samples[frame][1]-42.) < .1, (frame, samples[frame])
            if frame == 842:
                assert gs.get_time_seconds(world) > finder_start+.15
                u.log(f"GAZE_FINDER sprint={samples[827][1]:.3f} view={samples[842][1]:.3f}")
                cmd("FreeGaze.Check close")
                cmd("Input.-key LeftShift")
                cmd("Input.-key W")
            if frame == 913:
                assert abs(samples[frame][1]-110.) < .1
                finish("PASS")
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
