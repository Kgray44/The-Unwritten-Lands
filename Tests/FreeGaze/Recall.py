"""Solo editor test of lens invalidation on possession and a same-position Waymark visit."""
from pathlib import Path
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched


flags = set(u.SystemLibrary.get_command_line().split())
assert {"-GazeRecall","-FreeGaze","-GazeProbe","-WaymarkTest","-unattended",
        "-SaveToUserDir","-Deterministic","-benchmark","-fps=60"} <= flags
assert not flags.intersection({"-CompanionTest","-FieldCamera","-ExplorerCourse","-FiveFaces","-Embodiment"})
gs = u.GameplayStatics
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline = time.monotonic()+100
frame = 0
owner = None
waymark = None
position = None
done = False


def finish(result):
    global done,deadline
    done = True
    deadline = time.monotonic()+8
    u.log(f"GAZE_RECALL {result} frame={frame}")
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global frame,owner,waymark,position
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic()<deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.:
            return
        pawn = gs.get_player_character(world,0)
        if not owner and (not pawn or not pawn.character_movement.is_moving_on_ground()):
            return
        pc = pawn.get_controller()
        cam = gs.get_player_camera_manager(world,0)
        state = pc.local_walk_state()
        assert level.is_in_play_in_editor() and world!=editor.get_editor_world()
        assert state.solo and state.ready and state.waymarks and not state.first_person
        assert pc.get_view_target()==pawn and len(gs.get_all_actors_of_class(world,u.Character))==1
        owner = owner or (pc,pawn,cam)
        assert owner==(pc,pawn,cam)
        gear = pawn.get_component_by_class(u.ExplorerGear)
        outfit = pawn.get_component_by_class(u.ExplorerWardrobe)
        here = pawn.get_actor_location()
        gap = (cam.get_camera_location()-here).length()
        angle = cam.get_fov_angle()

        def check(action):
            u.SystemLibrary.execute_console_command(world,"FreeGaze.Check "+action,pc)

        def presentation(raised):
            assert bool(gear.near_body)==raised
            for part in (pawn.mesh,outfit.portrait,outfit.cloak):
                assert part and part.get_editor_property("owner_no_see")==raised

        if frame==0:
            root = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
            saved = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()
            assert saved.parent.parent==root/"Local" and saved.parent.name.startswith("GazeRecall-") and saved.name=="Saved"
            assert not list((saved/"SaveGames").glob("*.sav"))
            assert state.can_save and not pc.waymark_page(0,1)
            position = here
            pc.save_waymark()
            assert pc.local_walk_state().journey_succeeded
            waymark = pc.waymark_page(0,1)[0].slot_id
            assert waymark.startswith("Probe_") and len(list((saved/"SaveGames").glob("Probe_*.sav")))==1
            check("gradeStart")
            check("acquire")
        elif frame in (35,105,180):
            assert abs(angle-36.)<.1 and gap<100
            presentation(True)
            check("gradeFull")
            if frame==35:
                # Same actor and same tick. Distance-based cut detection cannot
                # hide a missing notification when the controller comes back.
                pc.un_possess()
                assert not pawn.get_controller()
                presentation(False)
                pc.possess(pawn)
                assert pawn.get_controller()==pc
                u.log("GAZE_RECALL possession")
            elif frame==105:
                assert (here-position).length()<5. and state.cooldown_seconds<=0.
                pc.open_waymark(waymark)
                assert pc.local_walk_state().journey_succeeded
                assert (pawn.get_actor_location()-here).length()<45.
                u.log("GAZE_RECALL visit")
            else:
                check("release")
        elif frame in (36,106,216):
            presentation(False)
            assert abs(angle-90.)<.1 and gap>200.
            check("gradeEnd")
            u.log(f"GAZE_RECALL_VIEW frame={frame} gap={gap:.2f} fov={angle:.2f}")
            if frame==216:
                assert (here-position).length()<10. and pawn.character_movement.is_moving_on_ground()
                assert [r.slot_id for r in pc.waymark_page(0,2)]==[waymark]
                finish("PASS")
        elif frame in (70,145):
            check("acquire")
        frame += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
