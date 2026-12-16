"""Two local PIE worlds. Launch only in a dedicated unattended editor with -CompanionTest."""
import time
import traceback
import unreal as u

assert "-CompanionTest" in u.SystemLibrary.get_command_line()
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic() + 42
done = False
stage = 0
after = 0.
last = ""

def finish():
    global done
    done = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def tick(dt):
    global stage, after, start, last
    if done:
        if not level.is_in_play_in_editor():
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if time.monotonic() > deadline:
            raise RuntimeError("Companion timeout " + last)
        if not level.is_in_play_in_editor():
            return
        worlds = u.EditorLevelLibrary.get_pie_worlds(False)
        host = next((w for w in worlds if gs.get_game_mode(w)), None)
        peer = next((w for w in worlds if not gs.get_game_mode(w)), None)
        if not host or not peer:
            last = f"worlds={len(worlds)}"
            return
        now = gs.get_time_seconds(host)
        if now < after:
            return
        walkers = [gs.get_all_actors_of_class(w, u.Character) for w in (host,peer)]
        local = gs.get_player_character(host,0)
        remote = gs.get_player_character(peer,0)
        last = f"host={len(walkers[0])} peer={len(walkers[1])} local={bool(local)} remote={bool(remote)}"
        if not local or not remote or any(len(team)!=2 for team in walkers):
            return
        other = next(p for p in walkers[0] if p != local)
        pc = remote.get_controller()
        here, there = remote.get_actor_location(), other.get_actor_location()
        if not remote.character_movement.is_moving_on_ground():
            return
        def key(k):
            u.SystemLibrary.execute_console_command(peer, "Input."+k, pc)
        if stage == 0:
            if (here-there).length() > 10:
                return
            assert (here-local.get_actor_location()).length()>90
            start = here
            u.log("GENESIS_PAIR joined " + last)
            pc.toggle_view()
            key("+key LeftShift")
            key("+key W")
            after = now + 2.0
        elif stage == 1:
            key("-key W")
            key("-key LeftShift")
            after = now + 1.0
        else:
            distance = (there-start).length()
            error = (there-here).length()
            u.log(f"GENESIS_PAIR server_cm={distance:.1f} discrepancy_cm={error:.1f}")
            assert distance > 350 and error < 15 and other.character_movement.is_moving_on_ground()
            assert (here-local.get_actor_location()).length() > 350
            u.log("GENESIS_PAIR PASS local listen server and remote client")
            finish()
        stage += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish()

handle = u.register_slate_post_tick_callback(tick)
try:
    settings = level.get_play_settings()
    settings.set_editor_property("play_net_mode", u.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process",True)
    settings.set_editor_property("play_number_of_clients",2)
    settings.set_editor_property("launch_separate_server",False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    u.log_error(traceback.format_exc())
    finish()
