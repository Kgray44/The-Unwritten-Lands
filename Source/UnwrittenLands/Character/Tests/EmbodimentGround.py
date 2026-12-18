"""Matched gait log for a clothed explorer. One UE frame per sample.

-WaymarkTest -unattended -RenderOffscreen -benchmark -fps=60. The movement
course adds -ExplorerCourse -Embodiment with the normal Wren trial fitting.
Without those two flags, exercise the ordinary Windward spawn and outfit.
"""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().lower().split())
course = "-explorercourse" in args
fps = 60 if "-fps=60" in args else 24
profile = "-groundprofile" in args
assert {"-unattended","-renderoffscreen","-waymarktest"} <= args
if profile:
    assert not course and "-csvgpustats" in args and "-explorershots" not in args
    assert not (args & {"-benchmark","-usefixedtimestep","-deterministic"})
    assert not any(a.startswith(("-fps=","-fixedfps=")) for a in args)
else:
    assert {"-benchmark",f"-fps={fps}"} <= args
assert ("-embodiment" in args)==course
assert "-classicwalker" not in args
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+175.
done = False
start = None
actor = None
frames = 0
last = None
peak = air = steps = 0
flags = set()
edges = set()
flight = 0.


def finish(message):
    global done, deadline
    u.log("EMBODY_GROUND "+message)
    deadline = time.monotonic()+8.
    done = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global actor, start, frames, last, peak, air, steps, yaw, flight
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>=deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic()>deadline:
            raise RuntimeError(f"Timeout at {frames}")
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.7:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        now = gs.get_time_seconds(world)
        if now==last:
            return
        elapsed = now-last if last is not None else 0.
        last = now
        pc = pawn.get_controller()
        motion = pawn.get_component_by_class(u.ExplorerMotion)
        outfit = pawn.get_component_by_class(u.ExplorerWardrobe)
        assert motion and outfit and outfit.boots and outfit.tunic
        if actor is None:
            actor = pawn
            assert outfit.tunic.get_skinned_asset().get_name()=="SK_RidgeTunic"
            assert outfit.portrait.get_editor_property("static_mesh").get_name()=="SM_WrenFace"
            if course:
                assert pawn.teleport(u.Vector(150,18000,16102),u.Rotator(yaw=0.))
            yaw = pawn.get_actor_rotation().yaw
            pc.set_control_rotation(u.Rotator(pitch=-8.,yaw=yaw))
            pc.toggle_clean_view()
            start = now
            u.log(f"EMBODY_GROUND start hz={0 if profile else fps} course={int(course)} yaw={yaw:.3f}")
            return
        assert pawn==actor and pc.get_view_target()==actor
        if now-start < .9:
            return

        def cmd(text):
            u.SystemLibrary.execute_console_command(world,text,pc)

        # Matched input edges in seconds. The course has 18 cm steps
        # followed by a 24% ramp. No positioning during measured travel.
        if course:
            route = ((.25,"+Gamepad_LeftY 0.55"),(1.5,"-Gamepad_LeftY"),(1.85,"+W"),
                     (3.3,"+LeftShift"),(5.2,"-LeftShift"),(5.2,"-W"),
                     (5.7,"+S"),(6.25,"-S"),(6.25,"+W"),(6.65,"+SpaceBar"),
                     (6.8,"-SpaceBar"),(8.3,"-W"),(8.85,"+W"),(10.65,"-W"))
            duration = 11.5
        else:
            route = ((.5,"+W"),(2.5,"+LeftShift"),(4.2,"+SpaceBar"),(4.4,"-SpaceBar"),
                     (5.45,"-W"),(5.45,"-LeftShift"),(5.95,"+S"),(6.7,"-S"),
                     (6.7,"+D"),(7.45,"-D"))
            duration = 8.25
        t = now-start-.9 if profile else frames/fps
        for when,event in route:
            if (when,event) not in edges and (t>=when if profile else frames==round(when*fps)):
                edges.add((when,event))
                cmd("Input."+event[0]+"key "+event[1:])
        pos = pawn.get_actor_location()
        vel = pawn.get_velocity()
        speed = math.hypot(vel.x,vel.y)
        ground = pawn.character_movement.is_moving_on_ground()
        peak = max(peak,speed)
        air += int(not ground)
        if course and 2610<pos.x<2840 and pos.z>16102: flags.add("stairs")
        if course and 3160<pos.x<3380 and ground: flags.add("slope")
        if 165<speed<215 and frames<1.5*fps: flags.add("analog")
        if abs(speed-430)<2.: flags.add("walk")
        angle = math.radians(yaw)
        forward = vel.x*math.cos(angle)+vel.y*math.sin(angle)
        across = vel.y*math.cos(angle)-vel.x*math.sin(angle)
        if forward < -200 and t>5.7: flags.add("reverse")
        if not course and across>200 and t>6.7: flags.add("sideways")
        if not ground: flight += elapsed
        if not ground and motion.sole_checks!=steps and frames>0:
            raise AssertionError(f"airborne query {frames}, {motion.sole_checks}, {steps}")
        steps = motion.sole_checks
        if profile:
            if t>=.35 and "start" not in edges:
                edges.add("start")
                cmd("CsvProfile START")
            if t>=duration-.85 and "stop" not in edges:
                edges.add("stop")
                cmd("CsvProfile STOP")
        else:
            bones = [pawn.mesh.get_socket_location(name) for name in (
                "pelvis","thigh_l","calf_l","foot_l","ball_l","thigh_r","calf_r","foot_r","ball_r")]
            values = [v for p in (pos,vel,*bones) for v in (p.x,p.y,p.z)]
            assert all(math.isfinite(v) for v in values)
            u.log(f"EMBODY_STEP {frames} {now-start:.6f} {int(ground)} {steps} {motion.contacts} "+
                  " ".join(f"{v:.4f}" for v in values))
        if "-explorershots" in args:
            cmd("Shot")
        frames += 1
        if (t>=duration if profile else frames>=round(fps*duration)):
            trace = motion.boot_probes
            plant = motion.boot_plants
            u.log(f"EMBODY_GROUND route={sorted(flags)} air={air} peak={peak:.2f} checks={steps} contacts={motion.contacts} "
                  f"left_right_probes={trace.x},{trace.y} left_right_plants={plant.x},{plant.y}")
            assert trace.x+trace.y==steps
            if "-explorerfooting" in args or (not course and "-explorerstockfeet" not in args):
                assert min(plant.x,plant.y)>0
            assert peak>755 and flight>.55 and ground and speed<2 and {"walk","reverse"}<=flags
            if course:
                assert {"stairs","slope","analog"}<=flags
            else:
                assert "sideways" in flags
            finish(f"PASS frames={frames}")
    except Exception:
        u.log_error(traceback.format_exc())
        finish(f"FAIL frame={frames}")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
