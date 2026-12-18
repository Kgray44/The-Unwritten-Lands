"""Ordinary Windward arrival to the creek. Match Core's PackagedFord input edges.

Use -unattended -RenderOffscreen -WaymarkTest -benchmark -fps=24.
No teleport, world changes, developer-only outfit or camera placement.
"""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().lower().split())
assert {"-benchmark","-fps=24","-unattended","-renderoffscreen","-waymarktest"}<=args
assert not {"-embodiment","-explorercourse","-classicwalker","-explorerrequests","-fivefaces"}&args
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+116.
done = False
last = None
first = None
index = 0
wet = []
steps = []


def finish(message):
    global done,deadline
    u.log("EMBODY_FORD_WALK "+message)
    deadline = time.monotonic()+8
    done = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global first,coast,index,last
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic()>deadline:
            raise RuntimeError(f"Timeout at {index}")
        world = editor.get_game_world()
        if not world:
            return
        now = gs.get_time_seconds(world)
        if now==last or now<1.75:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        pc = pawn.get_controller()
        pos = pawn.get_actor_location()
        dress = pawn.get_component_by_class(u.ExplorerWardrobe)
        gear = pawn.get_component_by_class(u.ExplorerGear)
        motion = pawn.get_component_by_class(u.ExplorerMotion)
        if first is None:
            assert math.hypot(pos.x,pos.y)<1. and pawn.character_movement.is_moving_on_ground()
            assert dress and dress.boots and gear and gear.has_sample and motion
            coast = gs.get_actor_of_class(world,u.Island)
            first = pawn
            pc.toggle_clean_view()
        else:
            assert abs(now-last-1./24.)<.003,(last,now)
        last = now
        assert pawn==first and pc.get_view_target()==pawn

        def cmd(text):
            u.SystemLibrary.execute_console_command(world,text,pc)

        if index==5:
            cmd("Input.+key S")
            cmd("Input.+key A")
        elif index==53:
            cmd("Input.-key S")
        elif index==116:
            cmd("Input.-key A")
        elif index in (144,180):
            pc.toggle_view()
        if 156<=index<180 or index>=192:
            assert dress.portrait.get_editor_property("owner_no_see")==(index<180)
        at = [coast.water_at(pawn.mesh.get_socket_location("ball_"+s),gear.last_sample) for s in "lr"]
        samples = tuple(int(w.valid and w.is_creek) for w in at)
        steps.append(samples)
        pair = gear.left_boot_wetness,gear.right_boot_wetness
        wet.append(pair)
        u.log(f"EMBODY_CROSS {index} {pos.x:.3f} {pos.y:.3f} {pos.z:.3f} {motion.contacts} "
              f"{samples[0]} {samples[1]} {pair[0]:.6f} {pair[1]:.6f} {motion.sole_checks}")
        if "-explorershots" in args and 48<=index<=143:
            cmd("Shot")
        if index==207:
            assert -2040.<pos.y<-1520. and pawn.get_velocity().length()<1.,pos
            assert any(left or right for left,right in steps), "Missed creek"
            assert min(motion.boot_probes.x,motion.boot_probes.y)>0 or "-explorerstockfeet" in args
            peak = [max(v) for v in zip(*wet)]
            assert max(peak)>max(wet[0])+.01, peak
            finish(f"PASS feet_at_water={sum(int(any(s)) for s in steps)} "
                  f"peak={peak} events={motion.contacts} first/third returned")
        index += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish(f"FAIL frame={index}")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
