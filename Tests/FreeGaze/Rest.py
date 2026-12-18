"""Solo PIE. Real ground sit and orbit, then an explicit synthetic support and optical contract probe."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args=set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze","-WaymarkTest","-GazeProbe","-GazeRest","-ExplorerCourse","-RenderOffscreen",
        "-unattended","-Deterministic","-benchmark","-fps=60"}<=args
assert not args.intersection({"-Embodiment","-ClassicWalker","-StockCamera"})
gs=u.GameplayStatics
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline=time.monotonic()+150
done=False
walker=last=None
frame=-60
shots=0


def finish(result):
    global done,deadline
    u.log(f"GAZE_REST {result} frame={frame} shots={shots}")
    done=True
    deadline=time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def delta(a,b):
    return abs((a-b+180.)%360.-180.)


def tick(_):
    global walker,frame,pc,half,origin,ticket,last,shots,high,heading,control,rig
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
        capsule=pawn.capsule_component
        if not walker:
            walker,pc=pawn,pawn.get_controller()
            half=capsule.get_scaled_capsule_half_height()
            pc.get_hud().set_editor_property("show_hud",False)
            # One setup on a flat course. No actor or view writes during measurement.
            pawn.set_actor_location(u.Vector(2000.,18000.,16000.+half+5.),False,True)
            pawn.set_actor_rotation(u.Rotator(yaw=0.),False)
            pc.set_control_rotation(u.Rotator(pitch=-6.,yaw=0.))
            return
        assert pawn==walker and pc.get_view_target()==pawn and pc==pawn.get_controller()
        assert half==capsule.get_scaled_capsule_half_height() and pc.local_walk_state().solo
        if frame<0:
            frame+=1
            return
        def cmd(s):
            u.SystemLibrary.execute_console_command(world,s,pc)
        cam=gs.get_player_camera_manager(world,0)
        pos=pawn.get_actor_location()
        facing=pawn.get_actor_rotation().yaw
        yaw=pc.get_control_rotation().yaw
        eye=cam.get_camera_location()-pos
        tilt=cam.get_camera_rotation()
        fov=cam.get_fov_angle()
        expr=pawn.get_component_by_class(u.ExplorerExpression)
        drop=expr.seated_amount()
        angle=delta(tilt.yaw,yaw)
        if frame==0:
            origin,high,heading,control=pos.copy(),eye.z,facing,yaw
            assert not pc.local_walk_state().first_person
            rig=cam.find_camera_modifier_by_class(u.FreeGazeCamera)
            assert rig
        if frame in (0,110,159,201,254,328,388,410,450,453,510,535,574,582,588,650):
            u.log(f"GAZE_REST_MARK f={frame} z={eye.z:.3f} side={eye.y:.3f} roll={tilt.roll:.3f} "
                  f"orbit={angle:.3f} fov={fov:.3f} sit={drop:.3f} heading={delta(facing,heading):.3f}")
        assert (pos-origin).length()<.5 and pawn.character_movement.is_moving_on_ground()
        assert math.isfinite(eye.length()+tilt.roll+tilt.pitch+angle+fov) and abs(tilt.roll)<3.01
        assert delta(facing,heading)<.05 and delta(yaw,control)<.05
        if frame==5:
            assert expr.perform_gesture(pc,u.ExplorerGesture.SIT)
            ticket=expr.expression.ticket.copy()
        if frame==110:
            assert drop>.999 and abs(high-eye.z-47.12)<1. and eye.length()>150.
        if frame==115:
            pc.toggle_view()
        if 159<=frame<=254:
            assert drop>.999 and pc.local_walk_state().first_person and abs(eye.z+12.)<2.
            assert abs(tilt.roll)<.01 and angle<=82.01
        edges={160:"+LeftAlt",165:"+MouseX 14",193:"+MouseX 0",204:"-LeftAlt",205:"-MouseX",
               410:"+LeftAlt",413:"+MouseX 14",449:"+MouseX 0",451:"-LeftAlt",452:"-MouseX"}
        if frame in edges:
            edge=edges[frame]
            cmd("Input."+edge[0]+"key "+edge[1:])
        if frame==201:
            assert 18.<angle<=82.01
        if frame==254:
            assert angle<.05
        if frame==260:
            assert expr.cancel_expression(pc,ticket)
        if frame in (328,650):
            assert drop==0. and abs(eye.z-64.)<2. and abs(fov-90.)<.01 and abs(tilt.roll)<.01
        if 330<=frame<580:
            # These samples test the camera contract. They are not a simulated or real canoe.
            up=u.Vector(0.,-.4,math.sqrt(.84))
            assert rig.submit_seat(capsule,up,1.,48.,1.)
            if frame==330:
                assert not rig.submit_seat(pawn.character_movement,up,1.,48.,1.)
                assert not rig.submit_seat(capsule,u.Vector(),1.,48.,1.)
            if frame==388:
                assert abs(eye.z-16.)<2. and abs(tilt.roll)<.01
                rig.set_editor_property("horizon_stabilization",0.)
            if frame==410:
                assert -3.01<tilt.roll<-2. and abs(eye.z-16.)<2.
            if frame==444:
                # Six frames before full lock, prediction must obey the same neck limit.
                cmd("FreeGaze.Check restAhead")
            if frame==450:
                assert abs(angle-82.)<.1
                cmd("FreeGaze.Check restBinocular")
            if frame==453:
                assert angle>20. and abs(fov-90.)<.01
            if frame in (510,535):
                assert abs(tilt.roll)<.01 and abs(fov-(18. if frame==510 else 7.))<.01
                cmd("FreeGaze.Check "+("restScope" if frame==510 else "restStow"))
            if frame==574:
                assert abs(fov-90.)<.01 and tilt.roll<-2.
                rig.set_editor_property("horizon_stabilization",1.)
        if frame==582:
            cmd("FreeGaze.Check restAhead")
        if "-GazeFilm" in args and 0<=frame<330 and frame%2==0:
            cmd("Shot")
            shots+=1
        if frame==650:
            assert shots==(165 if "-GazeFilm" in args else 0)
            finish("PASS")
            return
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
