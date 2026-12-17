"""Daylight turns in Showcase without changing the level or masking VSM warnings."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().split()
assert all(k in args for k in ("-unattended","-ShadowWalk"))
stress = "-ShadowStress" in args
soak = "-ShadowSoak" in args
assert stress != ("-FiveFaces" in args)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
if stress:
    # Replay the island that previously overflowed on arrival, without loading a save.
    island=gs.get_actor_of_class(editor.get_editor_world(), u.Island)
    recipe=island.get_editor_property("recipe")
    if not soak:
        recipe.set_editor_property("seed",-223513981)
    island.set_editor_property("recipe",recipe)
    island.set_editor_property("new_world_version",2)
if "-NaniteTrial" in args:
    island=gs.get_actor_of_class(editor.get_editor_world(), u.Island)
    fir=u.load_asset("/Game/UnwrittenLands/Environment/SM_FirNanite")
    assert fir and u.get_editor_subsystem(u.StaticMeshEditorSubsystem).get_nanite_settings(fir).get_editor_property("enabled")
    island.set_editor_property("spruce",fir)
    needles=u.load_asset("/Game/UnwrittenLands/Environment/MI_NaniteNeedles")
    assert needles
    island.set_editor_property("spruce_override",needles)
deadline = time.monotonic()+(650. if soak else 110.)
done = False
start = None
events = [(1.,"Input.+key W"), (7.,"Input.-key W"), (10.,"Shot"), (15.,"Shot"),
          (18.,"Input.+key W"), (21.,"Input.-key W"), (25.,"Shot"), (31.,"Input.+key W"),
          (35.,"Input.-key W"), (37.,"Shot"), (38.,"done")]
if soak:
    # Stay near the dense clearing on the ordinary v2 island. Turn through
    # successive shadow clipmaps beyond the first recorded 442 s overflow.
    events=[(1.,"Input.+key W"),(6.,"Input.-key W")]
    events.extend((t,"Shot") for t in (15.,125.,250.,375.,460.))
    events.append((480.,"done"))


def finish():
    global done,deadline
    done = True
    deadline = time.monotonic()+12.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global start
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            u.log("GENESIS_SHADOW DEFER player")
            finish()
            return
        if time.monotonic()>deadline:
            raise RuntimeError("Shadow walk timeout")
        world = editor.get_game_world()
        if not world:
            return
        now = gs.get_time_seconds(world)
        pawn = gs.get_player_character(world,0)
        if now<.75 or not pawn or not pawn.get_controller():
            return
        pc = pawn.get_controller()
        def send(cmd):
            u.SystemLibrary.execute_console_command(world,cmd,pc)
        if start is None:
            start = now
            state = pc.local_walk_state()
            assert state.showcase != stress and state.ready and state.waymarks == stress
            if not stress:
                assert not pc.waymark_page(0,1)
            send("sg.ShadowQuality 3")
            if "-ShadowStock" in args:
                for suffix in ("","Moving"):
                    send("r.Shadow.Virtual.ResolutionLodBiasDirectional"+suffix+" -1.5")
            if "-ShadowDiag" in args:
                send("r.Shadow.Virtual.NonNanite.NumPageAreaDiagSlots 8")
                send("r.Shadow.Virtual.NonNanite.LargeInstancePageAreaThreshold 32")
            send("r.Shadow.Virtual.ResolutionLodBiasDirectional")
            send("r.Shadow.Virtual.AllowScreenOverflowMessages")
        t = now-start
        yaw = 0. if t<7 else min(t-7,11)*65. + max(0.,t-21)*-93.
        if soak and t>=7.:
            yaw=(t-7.)*46. + 33.*math.sin(t*.73)
        pc.set_control_rotation(u.Rotator(pitch=-10.,yaw=yaw,roll=0.))
        if t>=events[0][0]:
            at,cmd=events.pop(0)
            u.log(f"GENESIS_SHADOW t={at} p={pawn.get_actor_location()} yaw={yaw:.1f}")
            if cmd=="done":
                u.log("GENESIS_SHADOW PASS")
                finish()
            elif cmd!="Shot" or "-ShadowShots" in args:
                send(cmd)
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_SHADOW FAIL")
        finish()


level.editor_request_begin_play()
token = u.register_slate_post_tick_callback(tick)
