"""Normal walking controls, isolated waymarks, no reference island or face shortcuts."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

flags=u.SystemLibrary.get_command_line()
assert all(k in flags for k in ("-unattended","-RainWalk","-WaymarkTest"))
assert "-FiveFaces" not in flags and "-FaceControls" not in flags
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
gs=u.GameplayStatics
deadline=time.monotonic()+70
events=[(1.5,"start"),(2.,"R"),(5.6,.52),(5.8,"R"),(9.5,1.),(10.,"walk"),
        (12.,"stop"),(12.3,"R"),(12.8,"reverse"),(13.4,"R"),(17.,1.),
        (17.4,"R"),(23.,0.),(24.,"finish")]
if "-ShoulderReview" in flags:
    events.extend([(6.3,"inspect"),(7.8,"close"),(8.6,"close"),(9.7,"release"),(11.6,"follow")])
    events.sort()
if "-RainSky" in flags:
    assert all(k in flags.split() for k in ("-Deterministic","-RainAudit","-fps=60"))
    assert "-ShoulderReview" not in flags
    events.extend([(6.5,"up"),(7.4,"sky"),(8.7,"level"),(14.6,"down"),(16.2,"level")])
    events.sort()
if "-StreakFilm" in flags:
    # Capture one frame per simulation step at each focal length. This
    # route measures appearance only. Never mix it into a timing sample.
    assert all(k in flags.split() for k in ("-ShoulderReview","-CoastShots","-Deterministic","-fps=30"))
    assert "-PairAudit" not in flags and "-csvGpuStats" not in flags
    for start,shot in ((8.86,"inspection"),(10.74,"walking")):
        events.extend((start+i/30.,shot) for i in range(15))
    events.sort()
    previous={}
done=False

def end():
    global done,deadline
    done=True
    deadline=time.monotonic()+9
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def tick(dt):
    global origin,retained,baseline
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            end()
            return
        assert time.monotonic()<deadline
        world=editor.get_game_world()
        if not world:
            return
        character=gs.get_player_character(world,0)
        now=gs.get_time_seconds(world)
        if not character or now<events[0][0]:
            return
        pc=character.get_controller()
        island=gs.get_actor_of_class(world,u.Island)
        def cmd(text):
            u.SystemLibrary.execute_console_command(world,text,pc)
        def rain():
            cmd("Input.+key R")
            cmd("Input.-key R")
        def photo():
            if "-CoastShots" in flags:
                cmd("Shot")
        event=events.pop(0)[1]
        intensity=island.climate_at(now).get_editor_property("rain")
        wet=island.ground_wetness(now)
        position=character.get_actor_location()
        sun=gs.get_actor_of_class(world,u.DirectionalLight).get_component_by_class(u.DirectionalLightComponent)
        power=sun.get_editor_property("intensity")
        if event=="start":
            assert intensity==0. and wet==0.
            origin=position
            baseline=power
        elif event=="R":
            rain()
        elif event in ("up","level","down"):
            pitch={"up":72.,"level":0.,"down":-47.}[event]
            pc.set_control_rotation(u.Rotator(roll=0,pitch=pitch,yaw=0))
        elif event=="sky":
            view=gs.get_player_camera_manager(world,0).get_camera_rotation().pitch
            assert view>65. and island.rain_at(position,now)>0.
            u.log(f"GENESIS_RAIN_SKY pitch={view:.2f}")
        elif event=="inspect":
            cmd("Input.+key RightMouseButton")
        elif event=="release":
            cmd("Input.-key RightMouseButton")
        elif event in ("inspection","walking"):
            lens=gs.get_player_camera_manager(world,0).get_fov_angle()
            assert abs(lens-(45. if event=="inspection" else 90.))<.2,lens
            if event in previous:
                assert abs(now-previous[event]-1./30.)<.001
            previous[event]=now
            u.log(f"GENESIS_STREAK {event} t={now:.4f} fov={lens:.2f} rain={island.rain_at(position,now):.4f}")
            photo()
        elif event in ("close","follow"):
            lens=gs.get_player_camera_manager(world,0).get_fov_angle()
            assert (lens<48.)==(event=="close"),lens
            assert island.rain_at(position,now)>0.
            u.log(f"GENESIS_SHOULDER {event} fov={lens:.2f}")
            photo()
        elif event=="walk":
            cmd("Input.+key W")
        elif event=="stop":
            cmd("Input.-key W")
            assert (position-origin).length()>400.
            photo()
        elif event=="reverse":
            assert 0.<intensity<1. and wet>.2
            retained=wet
            rain()
        elif event=="finish":
            assert 0.<wet<retained+.45 and character.character_movement.is_moving_on_ground()
            u.log(f"GENESIS_RAIN_WALK PASS cm={(position-origin).length():.1f} retained={wet:.3f}")
            end()
        else:
            local=island.rain_at(position,now)
            assert abs(intensity-event)<.001 and (local>0.)==(event>0.)
            assert abs(power-baseline*(1.-.72*event))<.01
            spray,=island.get_components_by_class(u.Spindrift)
            assert spray.is_mesh_section_visible(1)==(event>0.)
            u.log(f"GENESIS_RAIN_WALK target={event} local={local:.3f} wet={wet:.3f} sun={power:.3f}")
            photo()
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_RAIN_WALK FAIL")
        end()

level.editor_request_begin_play()
token=u.register_slate_post_tick_callback(tick)
