"""Two local PIE worlds. Launch only in a dedicated unattended editor with -CompanionTest."""
import time
import traceback
import unreal as u

assert "-CompanionTest" in u.SystemLibrary.get_command_line()
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
requested = time.monotonic()
deadline = requested + 42
done = False
stage = 0
after = 0.
last = ""
paired_sun = "-PairedSun" in u.SystemLibrary.get_command_line()
paired_wind = "-PairedWind" in u.SystemLibrary.get_command_line()

def island_state(world):
    """Sample once at join and again after movement. Keep world IDs out of logs."""
    islands = gs.get_all_actors_of_class(world, u.Island)
    if len(islands) != 1:
        raise RuntimeError(f"Expected one island, found {len(islands)}")
    island = islands[0]
    surface = island.get_components_by_class(u.GenesisTerrain)
    if len(surface) != 1:
        raise RuntimeError(f"Expected one terrain component, found {len(surface)}")
    batches = island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
    grove = sorted((b.get_editor_property("static_mesh").get_name(), b.get_instance_count())
                   for b in batches)
    if not grove:
        raise RuntimeError("Missing Windward grove")
    waves = ()
    if "-SwellTest" in u.SystemLibrary.get_command_line() and not paired_wind:
        from SwellProbe import check_swell
        waves = check_swell(island, True)
    return (waves, island.get_editor_property("world_id").export_text(),
            island.get_editor_property("recipe").export_text(),
            island.get_editor_property("authored_revision"),
            island.get_editor_property("tree_cover"), surface[0].get_name(), grove)


def finish():
    global done, deadline
    done = True
    deadline = time.monotonic() + 10
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def tick(dt):
    global stage, after, start, last, joined
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() > deadline:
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
        if not pc or not remote.character_movement.is_moving_on_ground():
            return
        def key(k):
            u.SystemLibrary.execute_console_command(peer, "Input."+k, pc)
        if stage == 0:
            if (here-there).length() > 10:
                return
            assert (here-local.get_actor_location()).length()>90
            start = here
            joined = island_state(host)
            if island_state(peer) != joined:
                raise RuntimeError("Host and peer island, terrain or grove differ at possession")
            u.log(f"GENESIS_PAIR joined {last} elapsed_s={time.monotonic()-requested:.3f} "
                  f"terrain={joined[-2]} grove={joined[-1]}")
            pc.toggle_view()
            if paired_sun:
                u.SystemLibrary.execute_console_command(host,"Input.+key T",local.get_controller())
            if paired_wind:
                u.SystemLibrary.execute_console_command(host,"Input.+key Y",local.get_controller())
            key("+key LeftShift")
            key("+key W")
            after = now + (1.75 if "-HoldSun" in u.SystemLibrary.get_command_line() else 0.)
        elif stage == 1:
            if paired_sun:
                u.SystemLibrary.execute_console_command(host,"Input.-key T",local.get_controller())
            if paired_wind:
                u.SystemLibrary.execute_console_command(host,"Input.-key Y",local.get_controller())
            after = now + 2.0
        elif stage == 2:
            key("-key W")
            key("-key LeftShift")
            after = now + (10.0 if paired_sun or paired_wind else 1.0)
        else:
            if island_state(host) != joined or island_state(peer) != joined:
                raise RuntimeError("Island state changed during paired movement")
            distance = (there-start).length()
            error = (there-here).length()
            host_eye = gs.get_player_camera_manager(host, 0).get_camera_location()
            peer_eye = gs.get_player_camera_manager(peer, 0).get_camera_location()
            host_gap = (host_eye-local.get_actor_location()).length()
            peer_gap = (peer_eye-here).length()
            u.log(f"GENESIS_PAIR server_cm={distance:.1f} discrepancy_cm={error:.1f} "
                  f"host_gap_cm={host_gap:.1f} peer_gap_cm={peer_gap:.1f}")
            if not (host_gap > 200 and peer_gap < 120):
                raise RuntimeError("Expected third-person host and first-person peer")
            if paired_sun:
                pitches = [gs.get_actor_of_class(w,u.DirectionalLight).get_actor_rotation().pitch
                           for w in (host,peer)]
                u.log(f"GENESIS_SUN_PAIR pitches={pitches}")
                assert all(abs(p + 9.) < .2 for p in pitches)
            assert distance > 350 and error < 15 and other.character_movement.is_moving_on_ground()
            if paired_wind:
                islands = [gs.get_actor_of_class(w,u.Island) for w in (host,peer)]
                from SwellProbe import check_swell
                assert check_swell(islands[0]) == check_swell(islands[1])
                states = [(i.wind_at(now).length(),i.swell_at(now),i.swell_at(now+15.)) for i in islands]
                assert all(air>12. and 1.3<gain<end and abs(end-1.65)<.001 for air,gain,end in states)
                assert all(abs(a-b)<.001 for a,b in zip(*states))
                u.log(f"GENESIS_FRONT_PAIR wind_and_swell={states}")
            assert (here-local.get_actor_location()).length() > 350
            u.log("GENESIS_PAIR PASS local listen server and remote client")
            finish()
        stage += 1
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_PAIR FAIL")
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
    u.log("GENESIS_PAIR FAIL")
    finish()
