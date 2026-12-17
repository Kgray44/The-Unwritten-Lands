"""Sample the moving waterline on the actual PIE collision transect."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

options = u.SystemLibrary.get_command_line()
assert all(flag in options for flag in ("-WaymarkTest", "-SwashReview", "-unattended"))
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
deadline = time.monotonic()+80
done = False
start = None
sample_at = 0.
samples = []
shots = set()

def finish():
    global done, deadline
    done = True
    deadline = time.monotonic()+10
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def tick(dt):
    global deadline, start, sample_at, centre, touched, exposed
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            u.log("GENESIS_SWASH DEFER player")
            finish()
            return
        assert time.monotonic()<deadline, "Swash review timeout"
        world = editor.get_game_world()
        if not world:
            return
        now = u.GameplayStatics.get_time_seconds(world)
        pawn = u.GameplayStatics.get_player_character(world,0)
        if not pawn or now<1. or now<sample_at:
            return
        pc = pawn.get_controller()
        coast = u.GameplayStatics.get_actor_of_class(world,u.Island)
        def at(x):
            return coast.sample_environment(u.Vector(x,0,0))
        if start is None:
            route=coast.trace_creek_course()
            for a,b in zip(route,route[1:]):
                assert a.z>b.z
                mid=(a+b)*.5
                assert abs(coast.sample_environment(mid).floor_z-mid.z)<.1
            if route:
                assert abs(route[-1].z)<.1
            u.log(f"GENESIS_DRAINAGE nodes={len(route)}")
            # Locate the first beach from the collidable floor, independently of swell.
            lo,hi = 4800.,17200.
            assert at(lo).floor_z>0. and at(hi).floor_z<0.
            for _ in range(16):
                mid=(lo+hi)*.5
                if at(mid).floor_z>0.:
                    lo=mid
                else:
                    hi=mid
            centre=(lo+hi)*.5
            here=centre-520.
            pawn.set_actor_location(u.Vector(here,0,at(here).floor_z+110.),False,True)
            pc.set_control_rotation(u.Rotator(roll=0,pitch=-18,yaw=23))
            start=now+1.5
            sample_at=start
            touched=exposed=False
            u.log(f"GENESIS_SWASH still_cm={centre:.2f}")
            return
        sample_at=now+.10
        def wet(x):
            return at(x).water.valid
        lo,hi=centre-1150.,centre+1150.
        assert not wet(lo) and wet(hi)
        for _ in range(10):
            mid=(lo+hi)*.5
            if wet(mid):
                hi=mid
            else:
                lo=mid
        edge=(lo+hi)*.5-centre
        samples.append(edge)
        touched |= wet(centre-55.)
        exposed |= not wet(centre+55.)
        phase = "flood" if edge<-160. else "ebb" if edge>160. else ""
        if phase and phase not in shots and ("-CoastShots" in options):
            u.SystemLibrary.execute_console_command(world,"Shot",pc)
            shots.add(phase)
            u.log(f"GENESIS_SWASH photo={phase} t={now:.2f} dx_cm={edge:.1f}")
        if now-start>=16.:
            assert len(samples)>55 and touched and exposed and max(samples)-min(samples)>250.
            u.log(f"GENESIS_SWASH PASS n={len(samples)} min_cm={min(samples):.1f} max_cm={max(samples):.1f} travel_cm={max(samples)-min(samples):.1f}")
            finish()
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_SWASH FAIL")
        finish()

if "-FilmTrial" in options:
    island = u.GameplayStatics.get_actor_of_class(editor.get_editor_world(),u.Island)
    for slot, name in (("ocean_material","MI_Lace"),("terrain_material","MI_Afterwash")):
        layer=u.load_asset("/Game/UnwrittenLands/Environment/"+name)
        assert layer
        island.set_editor_property(slot,layer)
level.editor_request_begin_play()
token = u.register_slate_post_tick_callback(tick)
