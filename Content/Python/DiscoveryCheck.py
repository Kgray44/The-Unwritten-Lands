"""Solo -unattended -WaymarkTest -FiveFaces -DiscoveryKeys -benchmark -fps=60.
Repeat with -FreeGaze. Require matching native GENESIS_VIEW_KEY PASS markers.
"""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

options=set(u.SystemLibrary.get_command_line().split())
assert {"-unattended","-WaymarkTest","-FiveFaces","-DiscoveryKeys","-benchmark","-fps=60"} <= options
trial="-FreeGaze" in options
gs=u.GameplayStatics
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
deadline=time.monotonic()+95.
done=False
pawn=None
frame=-24
actions=0


def finish(result):
    global deadline,done
    done=True
    u.log(f"GENESIS_DISCOVERY {result} keys={actions} trial={int(trial)}")
    deadline=time.monotonic()+6.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(_):
    global frame,pawn,actions
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic()<deadline
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.:
            return
        walker=gs.get_player_character(world,0)
        if not pawn and not walker:
            return
        pawn=pawn or walker
        assert pawn==walker
        pc=pawn.get_controller()
        cam=gs.get_player_camera_manager(world,0)
        lens=pawn.get_component_by_class(u.CameraComponent)
        state=pc.local_walk_state()
        assert state.ready and state.showcase
        fov=cam.get_fov_angle()

        def key(action):
            global actions
            u.SystemLibrary.execute_console_command(world,"Genesis.ViewKey "+action,pc)
            actions+=1

        if frame==0:
            assert pc.get_view_target()==pawn and abs(fov-90)<.2
            key("defaults")
            key("+Comma")
        elif frame==3:
            key("-Comma")
        elif frame==10:
            assert pc.get_view_target()!=pawn
            key("+RightMouseButton")
        elif frame==76:
            key("1RightMouseButton")
            assert pc.get_view_target()!=pawn
            if trial:
                assert abs(lens.get_editor_property("field_of_view")-90)<.2
            key("+Comma")
        elif frame==79:
            key("-Comma")
        elif frame==119:
            assert pc.get_view_target()==pawn and abs(fov-45)<.2, fov
            key("1RightMouseButton")
            key("-RightMouseButton")
        elif frame==166:
            assert abs(fov-90)<.2, fov
            key("0RightMouseButton")
            if not trial:
                finish("PASS")
                return
            key("swapW")
        elif frame==170:
            key("+W")
        elif frame==175:
            key("1LeftAlt")
            key("0W")
            key("+LeftAlt")
        elif frame==196:
            key("1LeftAlt")
            key("1W")
            assert pawn.get_velocity().length()>100.
            key("-LeftAlt")
        elif frame==202:
            key("1LeftAlt")
            key("0W")
            key("-W")
        elif frame==230:
            key("0LeftAlt")
            key("defaults")
            key("swapV")
        elif frame==235:
            key("+V")
        elif frame==240:
            key("1LeftAlt")
            key("+LeftAlt")
        elif frame==244:
            key("-LeftAlt")
        elif frame==249:
            assert pc.local_walk_state().first_person
            key("1LeftAlt")
            key("0V")
            key("-V")
        elif frame==286:
            assert state.first_person
            key("0LeftAlt")
            key("defaults")
            key("+V")
        elif frame==289:
            key("-V")
        elif frame==333:
            assert not state.first_person and abs(fov-90)<.2
            finish("PASS")
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
