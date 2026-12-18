"""Dedicated editor only. Use -WaymarkTest to isolate probe saves."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

assert "-WaymarkTest" in u.SystemLibrary.get_command_line()
wind_test = "-WindTest" in u.SystemLibrary.get_command_line()
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
args=u.SystemLibrary.get_command_line()
previous=[i for i,flag in enumerate(("-LegacyMeadow","-LegacyStrand","-LegacyRill","-LegacyShelf"),1) if flag in args]
if "-WindwardUpgrade" in args:
    assert not previous and "-unattended" in args
    assert u.GameplayStatics.get_actor_of_class(editor.get_editor_world(),u.Island).get_editor_property("new_world_version")==7
    previous=[5]
if previous:
    assert "-unattended" in args and len(previous)==1
    u.GameplayStatics.get_actor_of_class(editor.get_editor_world(),u.Island).set_editor_property("new_world_version",previous[0])
phase = 0
next_time = 1.0
deadline = time.monotonic() + 90
finished = False

def finish():
    global finished
    finished = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def advance(dt):
    global phase, next_time, original, second, saved, finished, selected
    if finished:
        if not level.is_in_play_in_editor():
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            u.log("GENESIS_WAYMARK DEFER player")
            finish()
            return
        if time.monotonic() > deadline:
            raise RuntimeError("Timeout")
        world = editor.get_game_world()
        if not world:
            return
        now = u.GameplayStatics.get_time_seconds(world)
        if now < next_time:
            return
        pawn = u.GameplayStatics.get_player_character(world,0)
        if not pawn:
            return
        pc = pawn.get_controller()
        pos = pawn.get_actor_location()
        actor = u.GameplayStatics.get_actor_of_class(world,u.Island)
        state = pc.local_walk_state()
        assert state.local and state.solo and state.ready and state.waymarks and not state.showcase
        sample = actor.sample_environment(pos)
        assert sample.valid and 0 <= sample.rain <= 1 and 0 <= sample.wetness <= 1
        assert (sample.wind-actor.wind_at(sample.server_seconds)).length()<.001
        assert abs(sample.gust-actor.gust_at(pos,sample.server_seconds,0.))<.001
        assert not actor.sample_environment(u.Vector(200000,200000,0)).valid
        seed = actor.get_editor_property("recipe").get_editor_property("seed")
        if previous:
            version=actor.get_editor_property("recipe").get_editor_property("version")
            target=7 if "-WindwardUpgrade" in args else previous[0]+1
            assert version==(target if phase>3 and phase not in (6,9) else previous[0])
            if phase==0:
                actor.set_editor_property("new_world_version",target)
            u.log(f"GENESIS_LAYOUT phase={phase} version={version}")
        u.log(f"WAYMARK_STEP {phase} x={pos.x:.1f} y={pos.y:.1f} z={pos.z:.1f}")
        def input_cmd(key):
            u.SystemLibrary.execute_console_command(world, "Input."+key, pc)
        next_time = now+1.5
        if phase == 0:
            original = seed
            if wind_test:
                input_cmd("+key Y")
            input_cmd("+key W")
        elif phase == 1:
            if wind_test:
                input_cmd("-key Y")
            input_cmd("-key W")
        elif phase == 2:
            assert pawn.character_movement.is_moving_on_ground() and pos.x>300
            saved = pos
            assert state.can_save
            pc.save_waymark()
            assert pc.local_walk_state().journey_succeeded
            selected = pc.waymark_page(0,1)[0].slot_id
            assert selected.startswith("Probe_") and not pc.waymark_page(-1,1)
            assert len(pc.waymark_page(0,100))<=12
            pc.new_island()
            assert not pc.local_walk_state().journey_succeeded
        elif phase == 3:
            assert seed==original
            pc.new_island()
            assert pc.local_walk_state().journey_succeeded
        elif phase == 4:
            assert seed != original and abs(pos.x)<10 and pawn.character_movement.is_moving_on_ground()
            second = seed
            assert pc.waymark_page(1,1)[0].slot_id==selected
            input_cmd("+key B")
            next_time = now
        elif phase == 5:
            input_cmd("-key B")
        elif phase == 6:
            assert seed == original and (pos-saved).length()<10
            pc.continue_walk()
        elif phase == 7:
            assert seed == second and abs(pos.x)<10 and pawn.character_movement.is_moving_on_ground()
            if wind_test:
                air = actor.wind_at(now).length()
                gain = actor.swell_at(now)
                mid = next(c for c in actor.get_components_by_class(u.ProceduralMeshComponent)
                           if c.get_name()=="Tide").get_material(0)
                observed = mid.get_scalar_parameter_value("SwellGain")
                assert air>13 and gain>1.15 and abs(gain-observed)<.04
                u.log(f"GENESIS_WIND_RELOAD air={air:.3f} gain={gain:.3f} material={observed:.3f}")
            pc.open_waymark("../invalid")
            assert not pc.local_walk_state().journey_succeeded
        elif phase == 8:
            assert seed==second
            pc.open_waymark(selected)
            assert pc.local_walk_state().journey_succeeded
        elif phase == 9:
            assert seed==original and (pos-saved).length()<10
            u.log("GENESIS_WAYMARK PASS save, new, earlier, continue, selected, invalid, sample")
            finish()
        phase += 1
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_WAYMARK FAIL")
        finish()

level.editor_request_begin_play()
handle=u.register_slate_post_tick_callback(advance)
