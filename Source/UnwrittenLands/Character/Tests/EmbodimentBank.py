"""Hold one real boot in the creek while the other and the capsule stay dry.

Run the fixed-step EmbodimentCrossing flags with -ExplorerWelt. Add
-BankRight for the opposite boot. No map, appearance or save edits.
"""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-unattended", "-WaymarkTest", "-Embodiment", "-ExplorerStride", "-ExplorerOutfit",
        "-ExplorerWelt", "-CreekReview", "-benchmark", "-fps=60"} <= args
assert "-NoPlantPickup" not in args
wet = int("-BankRight" in args)
dry = 1-wet
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+75.
done = False
started = None
reads = 0


def finish(result):
    global done, deadline
    u.log("EMBODY_BANK_HOLD "+result)
    done = True
    deadline = time.monotonic()+8.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def sockets(pawn):
    return [pawn.mesh.get_socket_location("ball_"+s) for s in ("l", "r")]


def placement(pawn, coast, now):
    # Project the actual idle stance onto each candidate bank. Prefer a
    # flat, non-tidal shelf to keep both feet within support trace range.
    p = pawn.get_actor_location()
    axes = pawn.get_actor_forward_vector(), pawn.get_actor_right_vector()
    offsets = [[(q.x-p.x)*a.x+(q.y-p.y)*a.y for a in axes] for q in sockets(pawn)]
    path = coast.trace_creek_course()
    segments = sorted(((a,b) for a,b in zip(path,path[1:]) if min(a.z,b.z)>150.),
                      key=lambda ab: (ab[0]+ab[1]).length())
    choices = []
    for a,b in segments[:5]:
        mid = (a+b)*.5
        direction = u.Vector(b.x-a.x, b.y-a.y, 0.)/math.hypot(b.x-a.x,b.y-a.y)
        normal = u.Vector(-direction.y, direction.x, 0.)
        if not coast.water_at(mid,now).is_creek:
            continue
        for sign in (-1, 1):
            outward = normal*sign
            along = direction*(sign if not wet else -sign)
            across = u.Vector(-along.y,along.x,0.)
            low, high = 0., 440.
            for _ in range(12):
                q = (low+high)/2.
                if coast.water_at(mid+outward*q, now).valid:
                    low = q
                else:
                    high = q
            for margin in (2., 5.):
                here = mid+outward*(high+margin)
                base = coast.sample_environment(here)
                feet = [coast.sample_environment(here+along*x+across*y) for x,y in offsets]
                w = feet[wet].water
                if (base.water.valid or feet[dry].water.valid or not w.valid or not w.is_creek
                        or w.surface_z-feet[wet].floor_z < .3):
                    continue
                pitch = max(abs(f.floor_z-base.floor_z) for f in feet)
                choices.append((pitch-.1*margin, u.Vector(here.x,here.y,base.floor_z+110.),
                                math.degrees(math.atan2(along.y,along.x))))
    assert choices, "No supported asymmetric creek placement"
    _, point, yaw = min(choices, key=lambda c:c[0])
    return point, yaw


def tick(dt):
    global started, first, reads, checks, measured
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic() < deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<3.:
            return
        now = gs.get_time_seconds(world)
        pawn = gs.get_player_character(world,0)
        assert pawn
        gear = pawn.get_component_by_class(u.ExplorerGear)
        coast = gs.get_actor_of_class(world,u.Island)
        outfit = pawn.get_component_by_class(u.ExplorerWardrobe)
        if started is None:
            assert gear.boot_wetness < .01 and gear.has_sample and outfit.boots.is_visible()
            point,yaw = placement(pawn, coast, now)
            pawn.set_actor_location(point,False,True)
            pawn.set_actor_rotation(u.Rotator(yaw=yaw),False)
            pc = pawn.get_controller()
            pc.set_control_rotation(u.Rotator(yaw=yaw,pitch=-12.))
            pc.toggle_clean_view()
            boom = pawn.get_component_by_class(u.SpringArmComponent)
            mode = u.PropertyAccessChangeNotifyMode.NEVER
            boom.set_editor_property("target_arm_length",106.,mode)
            boom.set_editor_property("socket_offset",u.Vector(0.,0.,0.),mode)
            boom.set_editor_property("target_offset",u.Vector(0.,0.,-75.),mode)
            started, first = now, pawn
            return
        assert pawn == first
        elapsed = now-started
        if elapsed<1.45:
            return
        if reads == 0:
            checks = gear.boot_support_checks
            measured = -1
        if measured == gear.boot_support_checks:
            assert elapsed<5.
            return
        measured = gear.boot_support_checks
        reads += 1
        assert pawn.character_movement.is_moving_on_ground() and pawn.get_velocity().length()<1.
        assert gear.has_sample and not gear.water_contact
        depths = gear.get_boot_support_depth_cm()
        d = depths.x,depths.y
        moisture = gear.left_boot_wetness,gear.right_boot_wetness
        foot = [coast.water_at(p,now) for p in sockets(pawn)]
        material = outfit.boots.get_material(0)
        mark = material.get_vector_parameter_value("WaterHeightCm")
        lines = mark.r,mark.g
        u.log(f"EMBODY_STANCE t={elapsed:.3f} checks={measured} left_cm={d[0]:.3f} right_cm={d[1]:.3f} "
              f"left={moisture[0]:.3f} right={moisture[1]:.3f} body={int(gear.water_contact)}")
        assert foot[wet].valid and foot[wet].is_creek and not foot[dry].valid
        assert d[wet]>.1 and d[dry]==0. and lines[wet]+.001>=d[wet] and lines[dry]<.001
        assert gear.boot_wetness==moisture[wet] and moisture[dry]<.01
        for i,name in enumerate(("LeftBootWetness","RightBootWetness")):
            assert abs(material.get_scalar_parameter_value(name)-moisture[i])<.001
        if reads==3 and "-ExplorerShots" in args:
            u.SystemLibrary.execute_console_command(world,"Shot",pawn.get_controller())
        if elapsed>3.65:
            assert 4<=measured-checks<=8 and moisture[wet]>.95
            finish(f"PASS wet={'right' if wet else 'left'} dry={moisture[dry]:.4f} samples={reads}")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


token = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
