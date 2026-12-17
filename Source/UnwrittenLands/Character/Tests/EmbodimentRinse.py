"""Dry and rain-soaked Wren or a separate Finch study in the same daylight. Actual local PIE exposures.

No wetness overrides, time dilation, frozen motion, material swaps or lighting
edits. Compare equal angles under Golden Coast before and after Ocean Tempest.
"""
from pathlib import Path
import sys
import time
import traceback

import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
from EmbodimentFinish import fitting_color
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().lower().split())
assert {"-waymarktest","-unattended","-facecontrols","-benchmark","-fps=24"}<=args
fit = "-finchrinse" in args
if fit:
    assert "-islandoutfit" not in args
    assert {"-embodiment","-explorerfinch","-explorerlark","-explorerfullhair","-explorersienna",
            "-explorerridge","-explorerwelt","-exploreroutfit"}<=args
else:
    assert "-islandoutfit" in args
    assert not any(flag.startswith(("-embodiment","-explorer","-classicwalker")) for flag in args)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+160.
done = False
tick_id = -72
first = None
last = None
samples = []
views = {}
# Inspection lens, yaw relative to the wearer, arm length and height in cm.
shots = (("portrait",155.,88.,57.),("mantle",147.,172.,35.),
         ("nape",51.,91.,57.),("back",15.,242.,9.),("boots",135.,127.,-60.))


def finish(result):
    global done,deadline
    u.log("EMBODY_RINSE "+result)
    deadline = time.monotonic()+8.
    done = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global tick_id,first,arm,yaw,coast,last
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic()>deadline:
            raise RuntimeError("Rinse timeout")
        world = editor.get_game_world()
        if not world:
            return
        now = gs.get_time_seconds(world)
        if now<1.7 or now==last:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        pc = pawn.get_controller()
        gear = pawn.get_component_by_class(u.ExplorerGear)
        dress = pawn.get_component_by_class(u.ExplorerWardrobe)
        mat = dress.portrait.get_material(0)
        dye = dress.tunic.get_material(0)
        assert gear.has_sample and dress.cloak.is_visible() and dress.tunic.is_visible()
        def cmd(text):
            u.SystemLibrary.execute_console_command(world,text,pc)
        mode = u.PropertyAccessChangeNotifyMode.NEVER
        if first is None:
            first = pawn
            coast = gs.get_actor_of_class(world,u.Island)
            coast.set_editor_property("transition_seconds",1.5)
            assert coast.select_face(1)
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            arm.set_editor_property("socket_offset",u.Vector(0,0,0),mode)
            yaw = pawn.get_actor_rotation().yaw+110.
            pawn.set_actor_rotation(u.Rotator(yaw=yaw),False)
            mesh,material_name = ("SM_FinchFace","M_LarkFace") if fit else ("SM_WrenFace","M_ChestnutFace")
            assert dress.portrait.get_editor_property("static_mesh").get_name()==mesh
            assert mat.get_editor_property("parent").get_name()==material_name
            assert abs(mat.get_vector_parameter_value("SkinTone").r-.31855)<.001
            assert dress.boots.get_material(0).get_editor_property("parent").get_name()=="M_WeltLeather"
            u.log(f"EMBODY_RINSE fit={mesh} finish={material_name}")
            assert mat.get_scalar_parameter_value("UseHairFlow")==1.
            assert dress.tunic.get_skinned_asset().get_name()=="SK_RidgeTunic"
            pc.toggle_clean_view()
            cmd("Input.+key RightMouseButton")
            cmd("r.ScreenPercentage 135")
        assert first==pawn and pc.get_view_target()==pawn
        last = now
        i = tick_id
        tick_id += 1
        if i==120:
            assert coast.select_face(3)
        if i==390:
            assert coast.select_face(1)
        if i==582:
            cmd("Input.-key RightMouseButton")
            assert len(samples)==10
            for a,b in zip(samples[:5],samples[5:]):
                assert max(a[:4])<.06 and min(b[:4])>.19,(a,b)
                assert b[4]<a[4]*.78 and b[5]<a[5]*.8,(a,b)
            assert samples[5][0]>samples[-1][0] and samples[5][1]>samples[-1][1]
            finish("PASS 5 matched daylight views after real rain")
            return
        phase = i-462 if i>=438 else i
        if phase>=120:
            return
        slot = max(0,phase//24)
        label,angle,distance,height = shots[slot]
        arm.set_editor_property("target_arm_length",distance,mode)
        arm.set_editor_property("target_offset",u.Vector(0,0,height),mode)
        pc.set_control_rotation(u.Rotator(yaw=yaw+angle))
        if phase<0 or phase%24!=21:
            return
        lens = gs.get_player_camera_manager(world,0)
        pos = lens.get_camera_location()-pawn.get_actor_location()
        fov = pawn.get_component_by_class(u.CameraComponent).get_editor_property("field_of_view")
        assert abs(fov-45.)<1.,fov
        if i>=462:
            assert (pos-views[label]).length()<1.,(label,pos,views[label])
        else:
            views[label] = pos
        assert abs(fitting_color(mat,"HairColor").r-.033)<.0001
        assert abs(mat.get_scalar_parameter_value("HairWetness")-dress.hair_wetness)<.001
        assert abs(dye.get_scalar_parameter_value("FabricWetness")-gear.fabric_wetness)<.001
        values = (dress.hair_wetness,gear.fabric_wetness,dress.hem_wetness,gear.boot_wetness,
                  mat.get_vector_parameter_value("HairColor").r,dye.get_vector_parameter_value("Russet").r)
        samples.append(values)
        u.log(f"EMBODY_LIGHT shot={len(samples)-1} view={label} clock={now:.3f} "
              f"camera_cm={pos.x:.3f},{pos.y:.3f},{pos.z:.3f} "
              "hair,tunic,hem,boots,hair_red,tunic_red="+",".join(f"{v:.5f}" for v in values))
        cmd("Shot")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
