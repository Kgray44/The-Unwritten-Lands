"""Normal Windward Wren. Fixed framing for a real-time matched PIE comparison.

Use -benchmark -fps=24 -unattended -RenderOffscreen -WaymarkTest
-ExplorerShots. Add -ExplorerStockGaze only to the reference capture.
"""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().lower().split())
assert {"-unattended","-renderoffscreen","-waymarktest","-benchmark","-fps=24"} <= args
assert not args.intersection({"-embodiment","-classicwalker","-explorerrequests"})
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+150.
done = False
last = None
first = None
index = -26
eyes, heads, near = [], [], []
writes, hidden = [], []


def check_glances():
    # Look for the first large lateral excursion after a quiet interval.
    # Use the actual material values and the attached head's world yaw.
    # The idle animation can move the head slightly even between looks.
    leads = []
    for i in range(3,len(eyes)-18):
        if abs(eyes[i])<.5 or max(map(abs,eyes[i-3:i]))>=.5:
            continue
        direction = math.copysign(1.,eyes[i])
        if max(direction*v for v in eyes[i:i+6])<2.5:
            continue
        first_turn = next((j for j in range(i,i+19)
                           if direction*math.remainder(heads[j]-heads[i-1],360.)>=1.),None)
        steps = [writes[j]-writes[j-1] for j in range(i,i+4)]
        lead = first_turn-i if first_turn is not None else None
        u.log(f"EMBODY_GLANCE frame={i} sign={direction:+.0f} lead_frames={lead} submissions={steps}")
        assert steps==[1,1,1,1],(i,steps)
        assert lead is not None and lead>=2,(i,lead)
        leads.append(lead)
    assert leads,"No complete lateral glance with measurable eye lead"
    return leads


def finish(message):
    global done,deadline
    u.log("EMBODY_ATTENTION "+message)
    deadline = time.monotonic()+8
    done = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global first,index,last,yaw,arm,offset,centre,distance,origin,drift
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
            raise RuntimeError("Attention timeout")
        world = editor.get_game_world()
        if not world:
            return
        now = gs.get_time_seconds(world)
        if now<1.7 or last==now:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        pc = pawn.get_controller()
        dress = pawn.get_component_by_class(u.ExplorerWardrobe)
        expr = pawn.get_component_by_class(u.ExplorerExpression)
        mode = u.PropertyAccessChangeNotifyMode.NEVER
        head = dress.portrait
        if first is None:
            assert expr and expr.can_express()
            assert head.get_editor_property("static_mesh").get_name()=="SM_WrenFace"
            assert head.get_material(0).get_editor_property("parent").get_name()=="M_ChestnutFace"
            first = pawn
            origin = pawn.get_actor_location()
            yaw = pawn.get_actor_rotation().yaw
            drift = dress.get_hair_step_count()
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            distance = arm.get_editor_property("target_arm_length")
            offset = arm.get_editor_property("socket_offset").copy()
            centre = arm.get_editor_property("target_offset").copy()
            arm.set_editor_property("socket_offset",u.Vector(),mode)
            arm.set_editor_property("target_offset",u.Vector(0,0,64),mode)
            arm.set_editor_property("target_arm_length",63.,mode)
            pc.toggle_clean_view()
            pc.set_control_rotation(u.Rotator(pitch=-1.,yaw=yaw+171.))
        if index>=0:
            assert abs(now-last-1./24.)<.003,(last,now)
        assert first==pawn and pc.get_view_target()==pawn
        assert (pawn.get_actor_location()-origin).length()<.5
        assert abs(math.remainder(pawn.get_actor_rotation().yaw-yaw,360.))<.1
        if 0<=index<288:
            assert not head.get_editor_property("owner_no_see")
            gaze = dress.gaze_degrees
            direction = head.get_world_rotation()
            data = (gaze.x,gaze.y,direction.yaw,direction.pitch,direction.roll,
                    dress.pupil_radius,dress.lid_tension)
            assert all(math.isfinite(v) for v in data) and abs(gaze.x)<6.5 and abs(gaze.y)<3.2
            material = head.get_material(0).get_vector_parameter_value("Gaze")
            assert abs(math.degrees(material.r)-gaze.x)<.0001
            assert abs(math.degrees(material.g)-gaze.y)<.0001
            assert abs(math.degrees(material.a)-dress.convergence_degrees)<.0001
            eyes.append(math.degrees(material.r))
            writes.append(dress.gaze_submissions)
            if index:
                assert 0<=writes[-1]-writes[-2]<=1
            heads.append(math.remainder(direction.yaw-yaw,360.))
            u.log(f"EMBODY_WATCH {index} {now:.6f} "+" ".join(f"{x:.5f}" for x in data))
            if "-explorershots" in args:
                u.SystemLibrary.execute_console_command(world,"Shot",pc)
        if index==288:
            for prop,value in (("socket_offset",offset),("target_offset",centre),("target_arm_length",distance)):
                arm.set_editor_property(prop,value,mode)
            pc.set_control_rotation(u.Rotator(yaw=yaw))
            pc.toggle_view()
        if 299<=index<321:
            assert head.get_editor_property("owner_no_see")
            view = gs.get_player_camera_manager(world,0).get_camera_location()-origin
            near.append(view)
            hidden.append(dress.gaze_submissions)
            assert (view-near[0]).length()<.2,view
        if index==321:
            pc.toggle_view()
        if index==337:
            assert not head.get_editor_property("owner_no_see")
            assert dress.get_hair_step_count()>drift and len(eyes)==288
            peak = max(map(abs,eyes))
            sweep = max(heads)-min(heads)
            u.log(f"EMBODY_ATTENTION eye_peak_deg={peak:.3f} yaw_range_deg={sweep:.3f} near={near[0]}")
            if "-explorerstockgaze" in args:
                assert peak<2.5
            else:
                assert peak>2.5 and sweep>4.
                leads = check_glances()
                assert len(hidden)==22 and len(set(hidden))==1
                assert dress.gaze_submissions>hidden[-1]
                u.log(f"EMBODY_GLANCE visible_writes={writes[-1]-writes[0]} hidden_writes=0 "
                      f"lead_frames={leads} resumed=yes")
            finish("PASS regular frames=288 and view round trip")
        last = now
        index += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish(f"FAIL frame={index}")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
