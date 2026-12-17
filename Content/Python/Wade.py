"""Unattended Windward PIE. Isolate saves with -WaymarkTest -WadeTest."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

options = u.SystemLibrary.get_command_line()
assert "-WaymarkTest" in options and "-WadeTest" in options
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
deadline = time.monotonic()+80
stage = 0
done = False
peak = 0.
captured = False
deep = False
old_limit_x = None
storm = "-StormWalk" in options
boots = "-WadeBoots" in options
bow_shots = "-WadeBow" in options
shadow_probe = "-WadeShadow" in options
return_probe = "-WadeEarlyReturn" in options
volume_probe = "-WadeVolume" in options
changed_shadows = []
volume_original = []
if shadow_probe or return_probe or volume_probe:
    assert bow_shots and "-Deterministic" in options and "-benchmark" in options and "-fps=60" in options
    assert sum((shadow_probe,return_probe,volume_probe))==1
    assert not storm and "-OpticsTrial" not in options
bow_frames = [45.,65.,85.,100.,110.,130.]
if bow_shots:
    assert "-unattended" in options and "-CoastShots" in options and not boots
if boots:
    assert "-unattended" in options
if "-RockProbe" in options:
    from pathlib import Path
    import sys
    sys.path.insert(0,str(Path(u.Paths.project_dir()).resolve()/"Tools"))
    import RockFit

def restore_shadows():
    while changed_shadows:
        part=changed_shadows.pop()
        if u.SystemLibrary.is_valid(part):
            part.set_cast_shadow(True)
            assert part.get_editor_property("cast_shadow")

def restore_volume():
    while volume_original:
        film,key,color=volume_original.pop()
        if u.SystemLibrary.is_valid(film):
            film.set_vector_parameter_value(key,color)
            actual=film.get_vector_parameter_value(key)
            assert all(abs(getattr(actual,c)-getattr(color,c))<1.e-8 for c in "rgb")

def compare_volume(world):
    # Change only this PIE world's existing dynamic instance. Keep each
    # channel's extinction fixed and leave all shadow casters enabled.
    island=u.GameplayStatics.get_actor_of_class(world,u.Island)
    tide,=[c for c in island.get_components_by_class(u.ProceduralMeshComponent) if c.get_name()=="Tide"]
    film=tide.get_material(0)
    assert isinstance(film,u.MaterialInstanceDynamic)
    keys=("ScatterPerCm","AbsorbPerCm")
    scatter,absorb=[film.get_vector_parameter_value(key) for key in keys]
    assert all(getattr(v,c)>0. for v in (scatter,absorb) for c in "rgb")
    volume_original.extend(((film,keys[0],scatter),(film,keys[1],absorb)))
    film.set_vector_parameter_value(keys[0],u.LinearColor(*[getattr(scatter,c)*.85 for c in "rgb"],scatter.a))
    film.set_vector_parameter_value(keys[1],u.LinearColor(*[getattr(absorb,c)+getattr(scatter,c)*.15 for c in "rgb"],absorb.a))
    after,other=[film.get_vector_parameter_value(key) for key in keys]
    for c in "rgb":
        assert abs(getattr(after,c)-.85*getattr(scatter,c))<1.e-8
        assert abs(getattr(after,c)+getattr(other,c)-getattr(scatter,c)-getattr(absorb,c))<1.e-8
    u.log("GENESIS_WADE scatter scale=0.85 extinction=matched")

def finish():
    global done, deadline
    restore_shadows()
    restore_volume()
    done = True
    deadline = time.monotonic()+12
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def tick(dt):
    global stage, deadline, peak, captured, returned, deep, old_limit_x
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            u.log("GENESIS_WADE DEFER player")
            finish()
            return
        if time.monotonic()>deadline:
            raise RuntimeError(f"Wade timeout stage={stage} peak={peak}")
        world = editor.get_game_world()
        if not world:
            return
        now = u.GameplayStatics.get_time_seconds(world)
        pawn = u.GameplayStatics.get_player_character(world,0)
        if not pawn or now<1.:
            return
        pc = pawn.get_controller()
        location = pawn.get_actor_location()
        x = location.x
        feet = location.z-pawn.capsule_component.get_scaled_capsule_half_height()
        assert feet>-170.
        def cmd(text):
            u.SystemLibrary.execute_console_command(world, text, pc)
        pitch=-70 if boots and 2<=stage<=3 else (-29 if x>6000 else -5)
        pc.set_control_rotation(u.Rotator(roll=0, pitch=pitch, yaw=0))
        if stage==0:
            assert abs(x)<30
            coast=u.GameplayStatics.get_actor_of_class(world,u.Island)
            assert abs(coast.get_editor_property("wade_limit")-145.)<.1
            if "-RockProbe" in options:
                RockFit.probe_rock_fit(coast)
            if storm:
                assert coast.select_face(3)
            cmd("Input.+key W")
            cmd("Input.+key LeftShift")
            stage=1
        elif stage==1 and x>5550:
            cmd("Input.-key LeftShift")
            if volume_probe:
                compare_volume(world)
            if shadow_probe:
                # Isolate the local walker's surface and seabed silhouettes.
                # Only touch live PIE components. Never edit the level or defaults.
                for part in pawn.get_components_by_class(u.PrimitiveComponent):
                    if part.get_editor_property("cast_shadow"):
                        changed_shadows.append(part)
                        part.set_cast_shadow(False)
                        assert not part.get_editor_property("cast_shadow")
                assert changed_shadows
                u.log(f"GENESIS_WADE shadow casters={len(changed_shadows)}")
            if boots:
                assert not pc.local_walk_state().first_person
                pc.toggle_view()
                assert pc.local_walk_state().first_person
            if storm and "-CoastShots" in options:
                cmd("Shot")
            stage=2
        elif stage==2 and feet<-6.:
            if boots:
                assert pc.local_walk_state().first_person
                u.log("GENESIS_WADE boots entering")
            u.log(f"GENESIS_WADE entered x={x:.2f} feet_cm={feet:.2f}")
            pc.save_waymark()
            assert not pc.local_walk_state().journey_succeeded
            stage=3
        elif stage==3:
            if bow_shots and bow_frames and -feet>=bow_frames[0]:
                u.log(f"GENESIS_WADE bow target={bow_frames.pop(0)} feet_cm={feet:.2f}")
                cmd("Shot")
                if return_probe and not bow_frames:
                    # Trigger the normal authority check during the last
                    # queued sheet on this disposable play world only.
                    coast=u.GameplayStatics.get_actor_of_class(world,u.Island)
                    coast.set_editor_property("wade_limit",130.)
                    u.log("GENESIS_WADE limit probe=130")
            if feet<-58. and old_limit_x is None:
                old_limit_x=x
            if not deep and feet<-120.:
                assert old_limit_x is not None and x>old_limit_x
                assert not pc.local_walk_state().can_save
                deep = True
                u.log(f"GENESIS_WADE deep x={x:.2f} feet_cm={feet:.2f} old_x={old_limit_x:.2f}")
                if "-CoastShots" in options:
                    cmd("Shot")
            if not captured and feet<-27. and "-CoastShots" in options:
                captured = True
                cmd("Shot")
            if peak-x>200:
                assert deep
                cmd("Input.-key W")
                if volume_probe:
                    assert len(volume_original)==2
                    restore_volume()
                    u.log("GENESIS_WADE volume restored")
                if return_probe:
                    coast=u.GameplayStatics.get_actor_of_class(world,u.Island)
                    coast.set_editor_property("wade_limit",145.)
                    assert abs(coast.get_editor_property("wade_limit")-145.)<.1
                    u.log("GENESIS_WADE limit restored")
                if shadow_probe:
                    assert changed_shadows
                    restore_shadows()
                    u.log("GENESIS_WADE shadows restored")
                if boots:
                    pc.toggle_view()
                    assert not pc.local_walk_state().first_person
                    u.log("GENESIS_WADE boots restored")
                returned=now
                u.log(f"GENESIS_WADE return x={x:.2f} peak={peak:.2f} extra_cm={peak-old_limit_x:.2f}")
                stage=4
        elif stage==4 and now-returned>1.3:
            if bow_shots:
                assert not bow_frames
            assert 4500<x<peak-200 and feet>10 and pawn.character_movement.is_moving_on_ground()
            if "-CoastShots" in options:
                cmd("Shot")
            u.log(f"GENESIS_WADE PASS dry_x={x:.2f} feet_cm={feet:.2f}")
            finish()
        peak=max(peak,x)
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_WADE FAIL")
        finish()

if "-OpticsTrial" in options:
    assert "-unattended" in options
    island = u.GameplayStatics.get_actor_of_class(editor.get_editor_world(), u.Island)
    optics = u.load_asset("/Game/UnwrittenLands/Environment/M_CoastalOptics")
    assert optics
    island.set_editor_property("ocean_material", optics)
level.editor_request_begin_play()
token = u.register_slate_post_tick_callback(tick)
