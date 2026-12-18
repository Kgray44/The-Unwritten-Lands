"""Over-shoulder V and lens entry. Use solo Windward at fixed 60 Hz with -GazeTurn."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

flags = set(u.SystemLibrary.get_command_line().split())
assert {"-unattended","-FreeGaze","-GazeProbe","-GazeTurn","-WaymarkTest",
        "-Deterministic","-benchmark","-fps=60"} <= flags
gs = u.GameplayStatics
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline = time.monotonic()+100
done = False
frame = -20
walker = last = None
legs = [[], []]


def finish(result):
    global done, deadline
    done = True
    deadline = time.monotonic()+8
    u.log(f"GAZE_TURN {result} frame={frame}")
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def review(rows, lens):
    assert len(rows)==51
    start=abs(rows[0][0])
    assert 160.<start<=180., start
    assert all(abs(r[0])<=abs(l[0])+.001 and abs(l[0]-r[0])<=5.501
               for l,r in zip(rows,rows[1:]))
    assert all(a*rows[0][0]>=-.001 for a,_,_,_ in rows)
    first=next(i for i,(a,_,_,_) in enumerate(rows) if abs(a)<.0001)
    assert 32<=first<=38 and all(abs(a)<.001 for a,_,_,_ in rows[first:])
    assert abs(rows[24][0])>20.  # the previous 400 ms handoff point
    assert rows[0][3]>200. and 10.<rows[-1][3]<90.
    if lens:
        assert all(36.<=f<=90. for _,_,f,_ in rows)
        assert all(b[2]<=a[2]+.0001 for a,b in zip(rows,rows[1:]))
        assert rows[24][2]>36.01 and all(abs(f-36.)<.01 for _,_,f,_ in rows[first+1:])
    else:
        # Input during the automatic return still updates the control basis.
        changed=[i for i,r in enumerate(rows) if abs(r[1]-rows[0][1])>.01]
        assert 14<=changed[0]<=17 and all(abs(f-90.)<.01 for _,_,f,_ in rows)
    u.log(f"GAZE_TURN_LEG lens={int(lens)} start={start:.3f} aligned={first} "
          f"old_end={rows[24][0]:.4f} final={rows[-1][0]:.4f} fov={rows[-1][2]:.2f}")


def diagonal(pc, cam, cmd, i):
    # Calibrate the input sign, orbit from one pitch extreme to the
    # other, then change the live basis before automatic return finishes.
    global sign
    def pitch():
        return (cam.get_camera_rotation().pitch+180.)%360.-180.
    if i==0:
        pc.set_control_rotation(u.Rotator(yaw=0.,pitch=0.))
    elif i==3:
        cmd("Input.+key MouseY 30")
    elif i==4:
        cmd("Input.+key MouseY 0")
    elif i==7:
        assert abs(pitch())>1.
        sign=math.copysign(1.,pitch())
        cmd("Input.-key MouseY")
        pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-82.*sign))
    elif i==10:
        cmd("Input.+key LeftAlt")
    elif i==12:
        cmd("Input.+key MouseX 30")
        cmd("Input.+key MouseY 80")
    elif i==36:
        cmd("Input.+key MouseX 0")
        cmd("Input.+key MouseY 0")
    elif i==40:
        assert pitch()*sign>65. and abs(cam.get_camera_rotation().yaw)>80.
        assert abs(pc.get_control_rotation().yaw)<.01
        cmd("Input.-key LeftAlt")
        pc.toggle_view()
    elif i==44:
        pc.set_control_rotation(u.Rotator(yaw=0.,pitch=75.*sign))
    elif i==46:
        assert 74.<pitch()*sign<90.
        pc.set_control_rotation(u.Rotator(yaw=0.,pitch=55.*sign))
    elif i==50:
        assert 54.<pitch()*sign<73.
        pc.toggle_view()
    elif i==56:
        pc.toggle_view()
    if 45<=i<=100:
        assert 54.<pitch()*sign<90. and abs(cam.get_camera_rotation().roll)<.01
    if i==100:
        assert pc.local_walk_state().first_person
        assert abs(pitch()*sign-55.)<.35 and abs(cam.get_camera_rotation().yaw)<.01
        assert abs((pc.get_control_rotation().pitch-55.*sign+180.)%360.-180.)<.01
        u.log(f"GAZE_TURN_DIAGONAL PASS sign={sign} pitch={pitch():.2f}")
        finish("PASS")


def tick(dt):
    global frame, walker, last, origin, facing
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>=deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic()<deadline
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        now=gs.get_time_seconds(world)
        if now==last:
            return
        if last is not None:
            assert abs(now-last-1./60.)<.0002
        last=now
        pawn=gs.get_player_character(world,0)
        if not walker:
            if not pawn or not pawn.character_movement.is_moving_on_ground():
                return
            walker=pawn
            origin=pawn.get_actor_location()
            facing=pawn.get_actor_rotation().yaw
        pc=pawn.get_controller()
        cam=gs.get_player_camera_manager(world,0)
        assert walker==pawn and pc and pc.get_view_target()==pawn
        assert (pawn.get_actor_location()-origin).length()<.1 and pawn.get_velocity().length()<.1
        assert abs(pawn.get_actor_rotation().yaw-facing)<.01
        def cmd(s):
            u.SystemLibrary.execute_console_command(world,s,pc)
        def probe(s):
            cmd("FreeGaze.Check "+s)
        if frame>=240:
            diagonal(pc,cam,cmd,frame-240)
            frame+=1
            return
        lens=frame>=110
        k=frame-(130 if lens else 0)
        if k==-20:
            pc.set_control_rotation(u.Rotator(pitch=-5.,yaw=0.))
        if k==-4:
            cmd("Input.+key LeftAlt")
        if k==0:
            cmd("Input.+key MouseX "+("-40" if lens else "40"))
        if k==25:
            cmd("Input.+key MouseX 0")
        j=k-30
        if 0<=j<=50:
            control=pc.get_control_rotation().yaw
            delta=(cam.get_camera_rotation().yaw-control+180.)%360.-180.
            assert math.isfinite(delta) and abs(cam.get_camera_rotation().roll)<.01
            gap=(cam.get_camera_location()-origin).length()
            row=(delta,control,cam.get_fov_angle(),gap)
            legs[int(lens)].append(row)
            u.log("GAZE_TURN_SAMPLE "+str(frame)+" "+" ".join(f"{v:.6f}" for v in row))
            if j==0:
                assert abs(control)<.01
                cmd("Input.-key LeftAlt")
                if lens:
                    probe("acquire")
                else:
                    pc.toggle_view()
            if lens and j in (30,37):
                probe("turnPrediction")
            if lens and j in (24,31,40,48):
                probe("turning" if j<40 else "aligned")
            if not lens and j in (14,15,18):
                cmd("Input."+{14:"+key MouseX 10",15:"+key MouseX 0",18:"-key MouseX"}[j])
            if j==50:
                review(legs[int(lens)],lens)
                if lens:
                    probe("release")
                else:
                    pc.toggle_view()
        if j==79:
            assert not pc.local_walk_state().first_person
            assert abs(cam.get_fov_angle()-90.)<.01 and (cam.get_camera_location()-origin).length()>200.
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
