"""Private Windward PIE. Compare a straight walk and a left/right glance with identical travel input."""
import time
import math
import traceback
import unreal as u
from GenesisPlayer import player_launched

flags=set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze","-GazeGlance","-WaymarkTest","-unattended","-RenderOffscreen",
        "-GazeProbe","-Deterministic","-benchmark","-fps=60","-WayfinderSkipFront"}<=flags
assert not flags.intersection({"-ExplorerCourse","-Embodiment","-StockCamera","-FiveFaces","-ClassicWalker"})
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs=u.GameplayStatics
done=False
frame=-30
pawn=last=None
timeout=time.monotonic()+145.
control="-GazeAhead" in flags
film="-GazeFilm" in flags
shots=0
# Removing one forced key can flush the rest in PIE. Replay the same key edges in
# both arms. Restore travel input on the same tick when releasing a held glance.
keys={2:("+V",),7:("-V",),52:("+W",),82:("+LeftAlt",),90:("+MouseX 14",),
      128:("+MouseX 0",),146:("-LeftAlt","+W"),190:("+LeftShift",),211:("+LeftAlt",),
      218:("+MouseX -14",),256:("+MouseX 0",),273:("-LeftAlt","+W","+LeftShift"),
      324:("-W","-LeftShift"),368:("+MouseX 5",),376:("+MouseX 0",),392:("-MouseX",)}
if control:
    for f in (90,218):
        keys[f]=("+MouseX 0",)


def finish(state):
    global done,timeout
    u.log(f"GAZE_GLANCE {state} ahead={int(control)} frame={frame} shots={shots}")
    timeout=time.monotonic()+8.
    done=True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def gap(a,b):
    return (a-b+180.)%360.-180.


def check_body(pc,pawn,cam,angle):
    # Diagnostic only. Resolve the live plane instead of assuming a particular
    # aspect ratio or engine default. Joint margins do not prove fabric clearance.
    dress=pawn.get_component_by_class(u.ExplorerWardrobe)
    gear=pawn.get_component_by_class(u.ExplorerGear)
    assert gear.near_body and gear.near_body.get_editor_property("only_owner_see")
    for part in (pawn.mesh,dress.portrait,dress.cloak):
        assert part.get_editor_property("owner_no_see")
    for part in (dress.tunic,dress.boots):
        assert part.is_visible() and not part.get_editor_property("owner_no_see")
        assert part.get_material(0).get_scalar_parameter_value("NearView")==1.
    width,height=pc.get_viewport_size()
    assert width>1 and height>1
    eye=cam.get_camera_location()
    yaw,pitch=map(math.radians,(angle.yaw,angle.pitch))
    forward=u.Vector(math.cos(yaw)*math.cos(pitch),math.sin(yaw)*math.cos(pitch),math.sin(pitch))
    def dot(a,b):
        return a.x*b.x+a.y*b.y+a.z*b.z
    corners=[pc.deproject_screen_position_to_world(float(x),float(y))[0]
             for x,y in ((0,0),(width,0),(0,height),(width,height))]
    depth=[dot(origin-eye,forward) for origin in corners]
    assert all(0.<d<=4.05 for d in depth) and max(depth)-min(depth)<.05,depth
    a,b,c,d=corners
    horizontal,vertical=b-a,c-a
    assert abs(dot(horizontal,vertical))<.02 and (d-b-vertical).length()<.02
    def nearest(joint):
        assert pawn.mesh.does_socket_exist(joint)
        point=pawn.mesh.get_socket_location(joint)-a
        def projected(axis):
            return axis*min(1.,max(0.,dot(point,axis)/dot(axis,axis)))
        return (point-projected(horizontal)-projected(vertical)).length()
    margins=[nearest(bone) for bone in ("neck_01","upperarm_l","upperarm_r")]
    assert all(math.isfinite(m) and 0.<m<120. for m in margins)
    u.log(f"GAZE_GLANCE_BODY {frame} {max(depth):.4f} "+" ".join(f"{m:.4f}" for m in margins))


def tick(_):
    global done,frame,pawn,pc,last,base,facing,origin,shots,sign,reference
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>timeout:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            return finish("DEFER player")
        assert time.monotonic()<timeout
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        now=gs.get_time_seconds(world)
        if now==last:
            return
        if last is not None:
            assert abs(now-last-1./60.)<.0002
        last=now
        actor=gs.get_player_character(world,0)
        if not pawn:
            if not actor or not actor.character_movement.is_moving_on_ground():
                return
            pawn=actor
            pc=pawn.get_controller()
            assert pawn.get_component_by_class(u.ExplorerWardrobe)
            assert gs.get_player_camera_manager(world,0).find_camera_modifier_by_class(u.FreeGazeCamera)
            pc.get_hud().set_editor_property("show_hud",False)
        state=pc.local_walk_state()
        assert pawn==actor and pc.get_view_target()==pawn and state.ready and state.solo
        cam=gs.get_player_camera_manager(world,0)
        angle=cam.get_camera_rotation()
        look=pc.get_control_rotation()
        body=pawn.get_actor_rotation().yaw
        pos=pawn.get_actor_location()
        speed=pawn.get_velocity().length()
        if frame==0:
            assert not state.first_person
            base=look.yaw
            facing=body
            origin=pos.copy()
        if frame>=50:
            turn=gap(angle.yaw,look.yaw)
            distance=(cam.get_camera_location()-pos).length()
            assert state.first_person and 0.<distance<110. and abs(cam.get_fov_angle()-90.)<.01
            assert abs(turn)<=82.01 and abs(angle.roll)<.01 and math.isfinite(speed+pos.z+angle.pitch)
            u.log(f"GAZE_GLANCE_SAMPLE {frame} {pos.x:.4f} {pos.y:.4f} {pos.z:.4f} {speed:.4f} "
                  f"{body:.4f} {look.yaw:.4f} {look.pitch:.4f} {turn:.4f}")
            check_body(pc,pawn,cam,angle)
            if frame<=367:
                assert abs(gap(look.yaw,base))<.01 and abs(gap(body,facing))<.1
            if control or frame in (185,319,365,409):
                assert abs(turn)<.05
            if frame in (140,265):
                assert speed>(200. if frame==140 else 500.)
                if not control:
                    assert abs(turn-(82. if frame==140 else -82.))<.1
            if not control and frame in (145,272):
                assert -85.<gap(angle.pitch,0.)<-42.
            if frame in (121,140,149,249,265,276):
                if frame in (140,265):
                    u.log(f"GAZE_GLANCE_DOWN {frame} {gap(angle.pitch,0.):.4f}")
                u.SystemLibrary.execute_console_command(world,"FreeGaze.Check glanceAhead",pc)
            if frame==365:
                assert (pos-origin).length()>1400. and speed<1.
            if frame==409:
                assert abs(gap(look.yaw,base))>3. and abs(turn)<.05
                assert shots==(180 if film else 0)
                return finish("PASS")
            if film and frame%2==0:
                u.SystemLibrary.execute_console_command(world,"Shot",pc)
                shots+=1
        if not control:
            # Calibrate the mouse-Y sign in the held turn before looking down.
            if frame==128:
                reference=angle.pitch
                u.SystemLibrary.execute_console_command(world,"Input.+key MouseY 35",pc)
            if frame==129:
                u.SystemLibrary.execute_console_command(world,"Input.+key MouseY 0",pc)
            if frame==132:
                assert abs(gap(angle.pitch,reference))>2.
                sign=-math.copysign(1.,gap(angle.pitch,reference))
            if frame in (132,259):
                u.SystemLibrary.execute_console_command(world,f"Input.+key MouseY {sign*30.}",pc)
            if frame in (144,271):
                u.SystemLibrary.execute_console_command(world,"Input.+key MouseY 0",pc)
        for edge in keys.get(frame,()):
            u.SystemLibrary.execute_console_command(world,"Input."+edge[0]+"key "+edge[1:],pc)
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
