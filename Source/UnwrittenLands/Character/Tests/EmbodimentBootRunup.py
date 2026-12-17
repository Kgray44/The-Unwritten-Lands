"""Hold a pair of planted boots in the advancing and receding surf.

Unattended solo -WaymarkTest at 24 Hz. The test uses the same world, seeded
transect and survey API as SwashReview. It sets the initial test placement
once and reads the actual collision supports for each subsequent reference.
"""
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-unattended","-RenderOffscreen","-WaymarkTest","-Embodiment","-ExplorerStride",
        "-ExplorerOutfit","-ExplorerWelt","-benchmark","-fps=24","-BootRunup"} <= args
assert "-NoPlantPickup" not in args
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+130
done = False
start = None
previous = None
shots = set()
counts = dict(samples=0,reused=0,rise=0,retreat=0,split=0,drain=0,changes=0)


def finish(result):
    global done, deadline
    u.log("EMBODY_BOOT_RUNUP "+result)
    done = True
    deadline = time.monotonic()+8.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def beach(island, pawn, stamp):
    # Choose a gentle beach with moving sea water on this world's +X
    # transect. Keep the feet across the slope and outside river channels.
    origin = island.get_actor_location()
    position = pawn.get_actor_location()
    forward = pawn.get_actor_forward_vector()
    right = pawn.get_actor_right_vector()
    toes = [pawn.mesh.get_socket_location("ball_"+side)-position for side in ("l","r")]

    def local(v,a):
        return v.x*a.x+v.y*a.y

    def at(x,y):
        return island.sample_environment(origin+u.Vector(x,y,0.))

    candidates = []
    for y in (0.,160.,-160.,380.,-380.):
        lo,hi = 4800.,17200.
        if at(lo,y).floor_z<=origin.z+9. or at(hi,y).floor_z>=origin.z:
            continue
        for _ in range(14):
            mid = (lo+hi)*.5
            if at(mid,y).floor_z>origin.z+9.:
                lo = mid
            else:
                hi = mid
        for delta in (0.,30.,-30.):
            x = .5*(lo+hi)+delta
            stand = at(x,y)
            if not stand.water.has_swell or stand.water.is_creek:
                continue
            # Ground a little above the mean level. All heights below are
            # sampled from Core. No assumption that water follows one plane.
            feet = [origin+u.Vector(x-local(t,right),y+local(t,forward),0.) for t in toes]
            floor = [island.sample_environment(q).floor_z for q in feet]
            if max(abs(z-stand.floor_z) for z in floor)>6.:
                continue
            split=full=empty=0
            for k in range(38):
                w = [island.water_at(q,stamp+2.+k*.4) for q in feet]
                if any(v.is_creek or not v.has_swell for v in w):
                    break
                wet = sum(v.valid and v.surface_z>z+.05 for v,z in zip(w,floor))
                split += wet==1
                full += wet==2
                empty += wet==0
            else:
                if full and empty:
                    score = split*2+min(empty,full)*.12
                    candidates.append((score,u.Vector(origin.x+x,origin.y+y,stand.floor_z+110.)))
    assert candidates, "No beach with advancing and receding water"
    return max(candidates,key=lambda q:q[0])[1]


def observe(world,pawn,gear,stamp,now):
    global previous, origin, plants, initial_checks
    support = gear.get_boot_support_depth_cm()
    values = (support.x,support.y)
    assert gear.has_sample and stamp>0. and min(values)>=0.,values
    assert pawn.character_movement.is_moving_on_ground() and pawn.get_velocity().length()<1.
    pts = [gear.get_boot_support_point(left) for left in (True,False)]
    water = [coast.water_at(p,stamp) for p in pts]
    assert all(w.has_swell and not w.is_creek for w in water)
    depths = [max(0.,w.surface_z-p.z) if w.valid else 0. for w,p in zip(water,pts)]
    assert max(abs(d-v) for d,v in zip(depths,values))<.015,(depths,values,stamp)
    assert all((p-pawn.mesh.get_socket_location("ball_"+k)).length()<13. for p,k in zip(pts,"lr"))
    outfit = pawn.get_component_by_class(u.ExplorerWardrobe)
    motion = pawn.get_component_by_class(u.ExplorerMotion)
    mat = outfit.boots.get_material(0)
    assert mat.get_editor_property("parent").get_name()=="M_WeltLeather"
    marks = mat.get_vector_parameter_value("WaterHeightCm")
    wet = (gear.left_boot_wetness,gear.right_boot_wetness)
    for i,name in enumerate(("LeftBootWetness","RightBootWetness")):
        assert abs(wet[i]-mat.get_scalar_parameter_value(name))<.001
        assert (marks.r,marks.g)[i]+.001>=values[i]
    assert gear.boot_wetness==max(wet)
    probes, reads = gear.boot_support_checks,gear.boot_water_samples
    active = tuple(d>.001 for d in depths)
    tag = "covered" if all(active) else "split" if any(active) else "exposed"
    counts["samples"]+=1
    counts["split"]+=sum(active)==1
    if previous is None:
        origin,plants,initial_checks = pawn.get_actor_location(),motion.contacts,probes
    else:
        old_stamp,checks,last,prior,damp = previous
        assert motion.contacts==plants and (pawn.get_actor_location()-origin).length()<1.
        assert .035<stamp-old_stamp<.21 and reads==last+1
        if probes==checks:
            counts["reused"]+=1
            counts["changes"]+=active!=prior
        if any(a and not b for a,b in zip(active,prior)):
            counts["rise"]+=1
        if any(b and not a for a,b in zip(active,prior)):
            counts["retreat"]+=1
            if not any(active):
                tag="retreat"
        if not any(active) and max(wet)<max(damp):
            counts["drain"]+=1
    previous = (stamp,probes,reads,active,wet)
    u.log(f"EMBODY_BOOT_WAVE t={stamp:.4f} probes={probes} reads={reads} "
          f"cm={values[0]:.3f},{values[1]:.3f} wet={wet[0]:.4f},{wet[1]:.4f} "
          f"line={marks.r:.3f},{marks.g:.3f} stage={tag}")
    if "-ExplorerShots" in args and tag not in shots:
        shots.add(tag)
        u.log("EMBODY_BEACH_SHOT "+tag)
        u.SystemLibrary.execute_console_command(world,"Shot",pawn.get_controller())
    if now-start>=20.:
        checks = probes-initial_checks
        assert counts["samples"]>125 and counts["reused"]>counts["samples"]*.6
        assert 12<=checks<=55 and all(counts.values()),(checks,counts)
        finish(f"PASS checks={checks} "+' '.join(f"{k}={v}" for k,v in counts.items()))


def tick(dt):
    global start, first, coast
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>=deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic()<deadline, "Beach route timed out"
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<3.:
            return
        now = gs.get_time_seconds(world)
        pawn = gs.get_player_character(world,0)
        gear = pawn.get_component_by_class(u.ExplorerGear)
        if start is None:
            first = pawn
            coast = gs.get_actor_of_class(world,u.Island)
            assert gear.has_sample and gear.get_editor_property("follow_boot_water")
            p = beach(coast,pawn,gear.last_sample)
            pawn.set_actor_location(p,False,True)
            pawn.set_actor_rotation(u.Rotator(yaw=90.),False)
            pc = pawn.get_controller()
            pc.toggle_clean_view()
            pc.set_control_rotation(u.Rotator(yaw=74.,pitch=-13.))
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            mode = u.PropertyAccessChangeNotifyMode.NEVER
            arm.set_editor_property("target_arm_length",110.,mode)
            arm.set_editor_property("socket_offset",u.Vector(0.,0.,0.),mode)
            arm.set_editor_property("target_offset",u.Vector(0.,0.,-72.),mode)
            start = now
            return
        assert pawn==first
        stamp = gear.last_sample
        if now-start<1.65 or previous and previous[0]==stamp:
            return
        observe(world,pawn,gear,stamp,now)
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


token = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
