"""Local-only two-world Windward trial. No profile changes or map writes."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().lower().split()
assert [v for v in args if v.startswith("-multihome")] == ["-multihome=127.0.0.1"]
assert {"-unattended","-fieldcamera","-waymarktest","-companiontest"} <= set(args)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+110
done = False
steps = None
due = 0.


def finish(result):
    global done,deadline
    u.log("FIELD_PAIR "+result)
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def sequence(host,peer):
    def both(world):
        local = gs.get_player_character(world,0)
        other, = [p for p in gs.get_all_actors_of_class(world,u.Character) if p!=local]
        return [p.get_component_by_class(u.FieldCamera) for p in (local,other)]
    def tap(world,name):
        for prefix in ("+","-"):
            cmd = "FieldCamera.TestKey "+prefix+name if "-fieldedges" in args else "Input."+prefix+"key "+name
            u.SystemLibrary.execute_console_command(world,cmd,gs.get_player_controller(world,0))
            yield .12
    def fov(world):
        return gs.get_player_camera_manager(world,0).get_fov_angle()
    while not all(both(host)+both(peer)):
        yield .1
    a,b = both(host)
    c,d = both(peer)
    yield .5
    turns = ((peer,c,b,host),(host,a,d,peer))
    for world,local,remote,observer in (turns[::-1] if "-fieldhostfirst" in args else turns):
        assert all(kit.camera_phase()==0 for kit in (a,b,c,d))
        yield from tap(world,"C")
        yield .6
        assert local.camera_phase()==remote.camera_phase()==2
        yield from tap(world,"RightMouseButton")
        yield .7
        u.log(f"FIELD_PAIR local={local.camera_phase()} remote={remote.camera_phase()} fov={fov(world):.2f} observer={fov(observer):.2f}")
        assert local.camera_phase()==remote.camera_phase()==4
        assert remote.prop.is_visible() and not remote.prop.get_editor_property("owner_no_see")
        assert abs(fov(world)-39.598)<.1 and abs(fov(observer)-90.)<.2
        yield from tap(world,"LeftMouseButton")
        for _ in range(32):
            if local.verified_prints==1:
                break
            yield .15
        assert local.verified_prints==1 and remote.verified_prints==0
        u.log(f"FIELD_AFTER_PRINT local={local.camera_phase()} remote={remote.camera_phase()} fov={fov(world):.2f} observer={fov(observer):.2f}")
        assert local.camera_phase()==remote.camera_phase()==4
        assert abs(fov(world)-39.598)<.1 and abs(fov(observer)-90.)<.2
        assert not gs.is_game_paused(observer) and not gs.is_game_paused(world)
        yield from tap(world,"C")
        yield .95
        assert local.camera_phase()==remote.camera_phase()==0
        assert not remote.prop.is_visible()
    assert a.verified_prints==c.verified_prints==1 and b.verified_prints==d.verified_prints==0


def tick(dt):
    global steps,due
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic()<deadline
        worlds = u.EditorLevelLibrary.get_pie_worlds(False)
        if len(worlds)!=2 or any(len(gs.get_all_actors_of_class(w,u.Character))!=2 or
                                  not gs.get_player_character(w,0) for w in worlds):
            return
        host, = [w for w in worlds if gs.get_game_mode(w)]
        peer, = [w for w in worlds if not gs.get_game_mode(w)]
        if steps is None:
            steps = sequence(host,peer)
        now = gs.get_time_seconds(host)
        if now>=due:
            due = now+next(steps)
    except StopIteration:
        finish("PASS")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
settings = level.get_play_settings()
settings.set_editor_property("play_net_mode",u.PlayNetMode.PIE_LISTEN_SERVER)
settings.set_editor_property("run_under_one_process",True)
settings.set_editor_property("play_number_of_clients",2)
settings.set_editor_property("launch_separate_server",False)
level.editor_request_begin_play_with_settings(settings)
