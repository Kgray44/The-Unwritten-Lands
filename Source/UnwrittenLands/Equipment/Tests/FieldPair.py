"""Local-only two-world Windward trial. No profile changes or map writes."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().lower().split()
assert [v for v in args if v.startswith("-multihome")] == ["-multihome=127.0.0.1"]
assert {"-unattended","-fieldcamera","-waymarktest","-companiontest"} <= set(args)
if "-fieldeyes" in args:
    assert {"-fieldduo","-fieldsitter","-fieldedges","-fieldevidence"}<=set(args) and "-fieldshoulders" not in args
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+110
done = False
steps = None
watch = None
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
    def begin_watch(world):
        # Follow the existing route on each editor tick, including time
        # spent inside the simulated button hold and worker handoff.
        global watch
        assert watch is None
        local,remote,observer = (c,b,host) if world==peer else (a,d,peer)
        count = local.verified_prints
        initial = (fov(world),fov(observer))
        started = time.monotonic()
        frames = 0
        def observe():
            nonlocal frames
            frames += 1
            state = (local.camera_phase(),remote.camera_phase())
            angles = (fov(world),fov(observer))
            ok = state[0] in (4,6) and state[1]==4 and remote.prop.is_visible()
            ok = ok and all(abs(x-y)<.2 for x,y in zip(initial,angles))
            done = local.verified_prints==count+1
            elapsed = time.monotonic()-started
            if not ok or done or elapsed>7.:
                side = "peer" if world==peer else "host"
                u.log(f"FIELD_HOLD side={side} ticks={frames} elapsed={elapsed:.3f} "
                      f"local={state[0]} remote={state[1]} lens={angles[0]:.2f} observer={angles[1]:.2f} saved={int(done)}")
                assert ok and done and state[0]==4 and elapsed<=7.
            return done
        watch = observe
    def tap(world,name):
        if name=="LeftMouseButton":
            begin_watch(world)
        for prefix in ("+","-"):
            cmd = "FieldCamera.TestKey "+prefix+name if "-fieldedges" in args else "Input."+prefix+"key "+name
            u.SystemLibrary.execute_console_command(world,cmd,gs.get_player_controller(world,0))
            yield .06 if name=="W" else .12
    def fov(world):
        return gs.get_player_camera_manager(world,0).get_fov_angle()
    while not all(both(host)+both(peer)):
        yield .1
    a,b = both(host)
    c,d = both(peer)
    yield .5
    original = (fov(host),fov(peer))
    assert all(abs(x-90.)<.2 for x in original)
    def restored():
        now = (fov(host),fov(peer))
        u.log(f"FIELD_PAIR_RESTORED host={now[0]:.2f} peer={now[1]:.2f}")
        assert all(abs(x-y)<.2 for x,y in zip(original,now))
    turns = ((peer,c,b,host),(host,a,d,peer))
    for world,local,remote,observer in (turns[::-1] if "-fieldhostfirst" in args else turns):
        assert all(kit.camera_phase()==0 for kit in (a,b,c,d))
        if "-fieldfacing" in args:
            pc=gs.get_player_controller(world,0)
            original_aim=pc.get_control_rotation()
            def verify_facing(mode,yaw):
                angles=[kit.get_owner().get_actor_rotation().yaw for kit in (local,remote)]
                u.log(f"FIELD_FACING {mode} target={yaw:.2f} local={angles[0]:.2f} remote={angles[1]:.2f}")
                assert all(abs((angle-yaw+180.)%360.-180.)<3. for angle in angles)
            yield from tap(world,"V")
            assert pc.local_walk_state().first_person
            pc.set_control_rotation(u.Rotator(roll=0.,pitch=-51.,yaw=original_aim.yaw+110.))
            yield 1.
            verify_facing("first",original_aim.yaw+110.)
            yield from tap(world,"V")
            assert not pc.local_walk_state().first_person
            pc.set_control_rotation(original_aim)
            yield .65
            verify_facing("orbit",original_aim.yaw+110.)
        yield from tap(world,"C")
        yield .6
        assert local.camera_phase()==remote.camera_phase()==2
        yield from tap(world,"RightMouseButton")
        yield .7
        u.log(f"FIELD_PAIR local={local.camera_phase()} remote={remote.camera_phase()} fov={fov(world):.2f} observer={fov(observer):.2f}")
        assert local.camera_phase()==remote.camera_phase()==4
        if "-fieldfacing" in args:
            verify_facing("raised",original_aim.yaw)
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
        restored()
    assert a.verified_prints==c.verified_prints==1 and b.verified_prints==d.verified_prints==0

    if "-fieldduo" in args:
        import math
        assert "-fieldedges" in args and "-freegaze" in args
        def aim(world,other):
            here = gs.get_player_character(world,0).get_actor_location()
            delta = other.get_owner().get_actor_location()-here
            u.log(f"FIELD_APPROACH distanceCm={delta.length():.2f}")
            assert 120.<delta.length()<450.
            pc = gs.get_player_controller(world,0)
            pc.set_control_rotation(u.Rotator(roll=0.,pitch=-5.,yaw=math.degrees(math.atan2(delta.y,delta.x))))
        for world,other in ((host,b),(peer,d)):
            aim(world,other)
            yield .3
            yield from tap(world,"W")
            yield .5
        for world,other in ((host,b),(peer,d)):
            aim(world,other)
            yield from tap(world,"C")
            yield .5
            yield from tap(world,"RightMouseButton")
            yield .8
        assert all(k.camera_phase()==4 for k in (a,b,c,d))
        assert b.prop.is_visible() and d.prop.is_visible()
        assert all(k.prop.get_editor_property("static_mesh").get_name()=="SM_ObservationCamera"
                   for k in (a,b,c,d))
        u.log("FIELD_INSTRUMENT SM_ObservationCamera local and remote")
        # Measure from each settled lens, including the height difference on sloping ground.
        for _ in range(2):
            for world,other in ((host,b),(peer,d)):
                eye = gs.get_player_camera_manager(world,0).get_camera_location()
                target = other.prop.get_world_location()
                delta = target-eye
                assert delta.length()>30.
                pc = gs.get_player_controller(world,0)
                pc.set_control_rotation(u.Rotator(roll=0.,pitch=math.degrees(math.atan2(delta.z,math.hypot(delta.x,delta.y))),
                                                yaw=math.degrees(math.atan2(delta.y,delta.x))))
            yield .4
        # One wide, scene-balanced view and one tighter, cool scene. Keep both
        # cameras raised while the two ordinary viewport requests serialize.
        for _ in range(4):
            yield from tap(host,"MouseScrollDown")
            yield from tap(peer,"MouseScrollUp")
        yield from tap(peer,"End")
        for world in (host,peer):
            yield from tap(world,"F")
        yield .8
        def independent():
            for world,mm in ((host,30.),(peer,70.)):
                assert abs(fov(world)-math.degrees(2.*math.atan(18./mm)))<.12
                assert not gs.is_game_paused(world)
        independent()
        for world,local,other in ((peer,c,a),(host,a,c)):
            prior = other.verified_prints
            subject = d if world==peer else b
            camera = gs.get_player_camera_manager(world,0)
            delta = subject.prop.get_world_location()-camera.get_camera_location()
            rotation = camera.get_camera_rotation()
            pitch,yaw = math.radians(rotation.pitch),math.radians(rotation.yaw)
            depth = math.cos(pitch)*(delta.x*math.cos(yaw)+delta.y*math.sin(yaw))+delta.z*math.sin(pitch)
            assert 30.<depth<450. and delta.length()**2-depth**2<36.
            u.log(f"FIELD_SUBJECT_DEPTH side={'peer' if world==peer else 'host'} cm={depth:.3f}")
            times = [gs.get_time_seconds(w) for w in (host,peer)]
            yield from tap(world,"LeftMouseButton")
            for _ in range(32):
                if local.verified_prints==2:
                    break
                yield .15
            independent()
            assert local.verified_prints==2 and other.verified_prints==prior
            assert not b.verified_prints and not d.verified_prints
            assert all(gs.get_time_seconds(w)>t for w,t in zip((host,peer),times))
            assert all(k.camera_phase()==4 for k in (a,b,c,d))
        for world,local,subject in ((host,a,b),(peer,c,d)):
            eye = gs.get_player_camera_manager(world,0).get_camera_location()
            expected = (subject.prop.get_world_location()-eye).length()
            measured = local.field_focus_distance_cm()
            u.log(f"FIELD_PORTRAIT expectedCm={expected:.2f} actualCm={measured:.2f}")
            assert abs(expected-measured)<8., "The portrait focused behind the other camera"
        u.log(f"FIELD_DUO views host={fov(host):.2f} peer={fov(peer):.2f}")
        yield from tap(peer,"C")
        yield 1.
        assert c.camera_phase()==b.camera_phase()==0 and a.camera_phase()==d.camera_phase()==4
        assert abs(fov(peer)-90.)<.2 and abs(fov(host)-61.928)<.12
        if "-fieldsitter" in args:
            # The other player has stowed voluntarily. Operate only this local photographer.
            pc=gs.get_player_controller(host,0)
            sitter=gs.get_player_controller(peer,0)
            initial=sitter.get_control_rotation()
            position=c.get_owner().get_actor_location()
            eye=gs.get_player_camera_manager(host,0).get_camera_location()
            eyes="-fieldeyes" in args
            if eyes:
                face=b.get_owner().get_component_by_class(u.ExplorerWardrobe).portrait
                assert face and face.is_visible()
                def pivot():
                    return face.get_world_transform().transform_location(u.Vector(7.84,-3.046,4.119))
            delta=(pivot() if eyes else b.get_owner().mesh.get_socket_location("head"))-eye
            pc.set_control_rotation(u.Rotator(roll=0.,pitch=math.degrees(math.atan2(delta.z,math.hypot(delta.x,delta.y))),
                                             yaw=math.degrees(math.atan2(delta.y,delta.x))))
            portrait_mm=105 if eyes else 55 if "-fieldshoulders" in args else 75
            for _ in range((portrait_mm-30)//5):
                yield from tap(host,"MouseScrollUp")
            for modifier in ("LeftControl","RightShift"):
                u.SystemLibrary.execute_console_command(host,"FieldCamera.TestKey +"+modifier,pc)
                yield .12
                for _ in range(3):
                    yield from tap(host,"MouseScrollDown")
                u.SystemLibrary.execute_console_command(host,"FieldCamera.TestKey -"+modifier,pc)
                yield .12
            yield from tap(host,"F")
            yield 3.
            if eyes:
                # Re-centre once after the dial changes. Do not steer the sitter.
                delta=pivot()-gs.get_player_camera_manager(host,0).get_camera_location()
                pc.set_control_rotation(u.Rotator(roll=0.,pitch=math.degrees(math.atan2(delta.z,math.hypot(delta.x,delta.y))),
                                                 yaw=math.degrees(math.atan2(delta.y,delta.x))))
                yield .3
            assert abs(fov(host)-math.degrees(2.*math.atan(18./portrait_mm)))<.12
            head=b.get_owner().mesh.get_socket_location("head")
            distance=(head-gs.get_player_camera_manager(host,0).get_camera_location()).length()
            u.log(f"FIELD_SITTER cm={distance:.3f}")
            if eyes:
                camera=gs.get_player_camera_manager(host,0)
                axis=camera.get_camera_rotation()
                p,y=math.radians(axis.pitch),math.radians(axis.yaw)
                def axial(point):
                    v=point-camera.get_camera_location()
                    return math.cos(p)*(v.x*math.cos(y)+v.y*math.sin(y))+v.z*math.sin(p)
                target=pivot()
                depth=axial(target)
                miss=math.sqrt(max(0.,(target-camera.get_camera_location()).length()**2-depth**2))
                u.log(f"FIELD_EYE target={depth:.3f} head={axial(head):.3f} offAxis={miss:.3f} "
                      f"lens={a.field_focus_distance_cm():.3f}")
            yield from tap(host,"LeftMouseButton")
            for _ in range(32):
                if a.verified_prints==3:
                    break
                yield .15
            assert a.verified_prints==3 and c.verified_prints==2 and not d.verified_prints and not b.verified_prints
            assert c.camera_phase()==b.camera_phase()==0 and a.camera_phase()==d.camera_phase()==4
            assert (position-c.get_owner().get_actor_location()).length()<1. and abs(fov(peer)-90.)<.2
            now=sitter.get_control_rotation()
            assert abs(now.yaw-initial.yaw)<.1 and abs(now.pitch-initial.pitch)<.1
            assert not gs.is_game_paused(peer)
        yield from tap(host,"C")
        yield 1.
        assert all(k.camera_phase()==0 and not k.prop.is_visible() for k in (a,b,c,d))
        restored()
        u.log("FIELD_DUO PASS")


def tick(dt):
    global steps,due,watch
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
        if watch is not None and watch():
            watch = None
        now = gs.get_time_seconds(host)
        if now>=due:
            due = now+next(steps)
    except StopIteration:
        finish("PASS" if watch is None else "FAIL missing post-shutter observation")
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
