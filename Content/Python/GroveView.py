"""A repeatable stand, turn and walk in the clearing. Dedicated editor only."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

options = u.SystemLibrary.get_command_line()
assert "-unattended" in options and "-GroveView" in options
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
coast = u.GameplayStatics.get_actor_of_class(editor.get_editor_world(), u.Island)
if "-MarramTrial" in options or "-GroundTrial" in options:
    from GroundTrial import apply_ground
    apply_ground(coast,options)
if "-NeedleTrial" in options:
    needles = u.load_asset("/Game/UnwrittenLands/Environment/M_FirNeedles")
    assert needles
    coast.set_editor_property("spruce_override",needles)
if "-FirTrial" in options:
    tree = u.load_asset("/Game/UnwrittenLands/Environment/SM_Fir")
    assert tree
    coast.set_editor_property("spruce", tree)
if "-SecondCoast" in options:
    recipe = coast.get_editor_property("recipe")
    recipe.set_editor_property("seed", 87651)
    coast.set_editor_property("recipe", recipe)
shots = "-CoastShots" in options
stone_review = "-StoneAudit" in options
deadline = time.monotonic()+75.
done = False
stage = 0
start = None


def finish():
    global done, deadline
    done = True
    deadline = time.monotonic()+12.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global start, stage, yaw, origin
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            u.log("GENESIS_GROVE_VIEW DEFER player")
            finish()
            return
        if time.monotonic()>deadline:
            raise RuntimeError("Grove view timeout")
        w = editor.get_game_world()
        if not w:
            return
        gs = u.GameplayStatics
        now = gs.get_time_seconds(w)
        pawn = gs.get_player_character(w,0)
        if now<1. or not pawn or not pawn.get_controller():
            return
        pc = pawn.get_controller()
        p = pawn.get_actor_location()
        def send(cmd):
            u.SystemLibrary.execute_console_command(w,cmd,pc)
        if start is None:
            island = gs.get_actor_of_class(w,u.Island)
            meshes = ("SM_BoulderFit",) if stone_review else ("SM_Fir","SM_FirRange","SM_FirNanite","SM_Spruce")
            batch = next(b for b in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
                         if b.get_editor_property("static_mesh").get_name() in meshes)
            if "-OpenNeedles" in options:
                assert "-NeedleTrial" in options
                material = batch.get_material(0)
                assert isinstance(material, u.MaterialInstanceDynamic)
                material.set_scalar_parameter_value("NeedleDensity", .38)
                material.set_scalar_parameter_value("NeedleTransmission", .45)
                assert abs(material.get_scalar_parameter_value("NeedleDensity")-.38)<.001
                u.log("GENESIS_NEEDLES density=.38 transmission=.45")
            origin = p
            nearest = min((batch.get_instance_transform(i,True).translation-p
                           for i in range(batch.get_instance_count())), key=lambda v:v.length())
            yaw = math.degrees(math.atan2(nearest.y,nearest.x))
            start = now
            u.log(f"GENESIS_VIEWPOINT yaw={yaw:.2f} distance_cm={nearest.length():.1f}")
        t = now-start
        if stone_review:
            pc.set_control_rotation(u.Rotator(roll=0.,pitch=-22.,yaw=yaw))
            events = ((.45,"Input.+key W"),(1.4,"Input.-key W"),(2.8,"Shot"),
                      (3.1,"Input.+key V"),(3.2,"Input.-key V"),(4.5,"Shot"),(7.8,"Shot"))
            if stage<len(events) and t>=events[stage][0]:
                cmd = events[stage][1]
                if cmd!="Shot" or shots:
                    send(cmd)
                stage+=1
            if t>9.:
                assert stage==len(events) and pawn.character_movement.is_moving_on_ground()
                u.log(f"GENESIS_STONE_VIEW PASS travel_cm={(origin-p).length():.1f}")
                finish()
            return
        sweep = min(max((t-6.)/4.,0.),1.)
        pitch = 10. + 24.*math.sin(sweep*math.pi)
        if "-LookDown" in options:
            pitch = -15. - 46.*math.sin(sweep*math.pi)
        pc.set_control_rotation(u.Rotator(roll=0.,pitch=pitch,yaw=yaw+35.*sweep))
        events = ((.4,"Input.+key G"),(.5,"Input.-key G"),(1.4,"Input.+key G"),(1.5,"Input.-key G"),
                  (3.6,"Shot"),(3.9,"Input.+key V"),(4.0,"Input.-key V"),(4.5,"Input.+key W"),
                  (5.15,"Input.-key W"),(5.9,"Shot"),(8.0,"Shot"),(10.2,"Shot"))
        if stage<len(events) and t>=events[stage][0]:
            cmd = events[stage][1]
            if cmd!="Shot" or shots:
                send(cmd)
            stage+=1
        if t>11.:
            dist=(origin-p).length()
            assert stage==len(events) and dist>100. and pawn.character_movement.is_moving_on_ground()
            assert (gs.get_player_camera_manager(w,0).get_camera_location()-p).length()<120.
            u.log(f"GENESIS_GROVE_VIEW PASS travel_cm={dist:.1f}")
            finish()
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_GROVE_VIEW FAIL")
        finish()


level.editor_request_begin_play()
token=u.register_slate_post_tick_callback(tick)
