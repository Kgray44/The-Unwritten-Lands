"""Local controlled-camera test in a disposable Windward PIE world."""
import math
import time
import traceback

from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from EmbodimentFinish import desired_finish, fitted_head
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().split()
portrait_override = desired_finish(u,args)
island = "-IslandOutfit" in args
assert "-unattended" in args and "-WaymarkTest" in args
if island:
    assert "-Embodiment" not in args and "-ClassicWalker" not in args
    assert not any(s.startswith("-Explorer") and s!="-ExplorerShots" for s in args)
else:
    assert "-Embodiment" in args and "-ExplorerBody" in args
    assert "-ExplorerOutfit" in args or ("-ExplorerLayers" in args and "-ExplorerPack" in args)
if "-FingerStudy" in args:
    assert {"-ExplorerExpression","-ExplorerStride","-ExplorerOutfit","-benchmark","-fps=60"}<=set(args)
outfit = island or "-ExplorerOutfit" in args
weather = outfit and "-FaceControls" in args
island_fields = []
history = []
returns = []
moisture = []
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+115
start = None
done = False
last = -1
sampled = set()
travel = []
pitches = (0, -45, -78, -83, -65, -82, -44, 25, -24, -77, -12)


def finish(result):
    global done, deadline
    u.log("EMBODY_VIEW " + result)
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def continuity(pawn):
    # Inspect the just-completed game tick before issuing the next
    # camera command. This also covers the first six visible ticks.
    dress = pawn.get_component_by_class(u.ExplorerWardrobe)
    hidden = dress.portrait.get_editor_property("owner_no_see")
    steps = dress.get_hair_step_count()
    uploads = dress.get_hair_upload_count()
    crown = dress.get_hair_guide_offset(0)
    if history:
        prior,_,submissions,_ = history[-1]
        if hidden:
            assert uploads==submissions, (uploads,submissions)
        else:
            assert uploads==submissions+1, (uploads,submissions)
            if prior:
                returns.append(len(history))
            if returns and len(history)-returns[-1]<6:
                assert crown.length()>.0001, "Crown reset on return"
                u.log(f"EMBODY_RETURN event={len(returns)} tick={len(history)-returns[-1]} "
                      f"crown_cm={crown.length():.5f} steps={steps} uploads={uploads}")
    history.append((hidden,steps,uploads,dress.hair_wetness))


def island_hair(pawn,stage):
    from EmbodimentHairField import record
    dress = pawn.get_component_by_class(u.ExplorerWardrobe)
    assert dress and dress.boots and dress.tunic and dress.cloak
    assert dress.tunic.get_skinned_asset().get_name()=="SK_RidgeTunic"
    assert dress.portrait.get_editor_property("static_mesh").get_name()=="SM_WrenFace"
    face = dress.portrait.get_material(0)
    assert face.get_editor_property("parent").get_name()=="M_ChestnutFace"
    col = face.get_vector_parameter_value("SkinTone")
    assert max(abs(v-k) for v,k in zip((col.r,col.g,col.b),(.31855,.15896,.08866)))<.0001
    assert not dress.portrait.get_editor_property("owner_no_see")
    record(u,dress,stage)
    field = face.get_texture_parameter_value("HairFlow")
    guide = dress.get_hair_guide_offset(0)
    assert guide.length()>.0001
    if island_fields:
        assert field==island_fields[0][0] and face==island_fields[0][1]
    island_fields.append((field,face,guide))
    u.log(f"EMBODY_ISLAND stage={stage} crown={guide} wet={dress.hair_wetness:.4f}")


def tick(dt):
    global start, last, first, view, arm, original, evaluation, done, coast
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() > deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player launch")
            return
        if time.monotonic() > deadline:
            raise RuntimeError("View timeout")
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world) < 1.:
            return
        pawn = gs.get_player_character(world, 0)
        if not pawn or not pawn.get_controller():
            return
        pc = pawn.get_controller()
        now = gs.get_time_seconds(world)
        gear = pawn.get_component_by_class(u.ExplorerGear)
        assert gear and gear.has_sample

        def key(text):
            u.SystemLibrary.execute_console_command(world, "Input."+text, pc)

        if start is None:
            first, start = pawn, now
            if island:
                island_hair(pawn,-1)
            if "-ExplorerRidge" in args:
                tunic = pawn.get_component_by_class(u.ExplorerWardrobe).tunic
                assert tunic.get_skinned_asset().get_name()=="SK_RidgeTunic"
                u.log("EMBODY_REFIT PASS Ridge before perspective changes")
            if portrait_override:
                head = pawn.get_component_by_class(u.ExplorerWardrobe).portrait
                assert head.get_editor_property("static_mesh").get_name() == fitted_head(args)
                assert head.get_material(0).get_editor_property("parent").get_name() == portrait_override
                u.log("EMBODY_HAZEL PASS owner portrait before perspective changes")
            evaluation = pawn.mesh.get_editor_property("visibility_based_anim_tick_option")
            views = [x for x in u.ObjectIterator(u.ExplorerFraming) if isinstance(x.get_outer(), u.LocalPlayer)]
            assert len(views) == 1
            view = views[0]
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            base = arm.get_editor_property("socket_offset")
            original = u.Vector(base.x, base.y, base.z)
            pc.toggle_clean_view()
            if weather:
                coast = gs.get_actor_of_class(world, u.Island)
                coast.set_editor_property("transition_seconds", 3.)
        assert pawn == first
        if island:
            continuity(pawn)
        t = now-start
        stage = int(t/.85)
        if weather and stage >= len(pitches):
            offset = t-.85*len(pitches)
            phase = int(offset/5.)
            if phase < 5:
                if last != len(pitches)+phase:
                    last = len(pitches)+phase
                    assert coast.select_face(phase)
                    if phase == 0:
                        pc.toggle_view()
                        pc.set_control_rotation(u.Rotator(roll=0, pitch=-79, yaw=0))
                if offset-phase*5 > 4.1 and len(moisture) == phase:
                    dress = pawn.get_component_by_class(u.ExplorerWardrobe)
                    assert gear.near_body and dress.portrait.get_editor_property("owner_no_see")
                    assert dress.cloak.get_editor_property("owner_no_see")
                    for part in (dress.boots, dress.tunic):
                        assert not part.get_editor_property("owner_no_see")
                        assert part.get_material(0).get_scalar_parameter_value("NearView") > .9
                        assert abs(part.get_material(0).get_scalar_parameter_value("FabricWetness")-gear.fabric_wetness)<.001
                    moisture.append(gear.fabric_wetness)
                    u.log(f"EMBODY_NEAR phase={phase} wet={moisture[-1]:.3f} shoe={gear.boot_wetness:.3f}")
                    if "-ExplorerShots" in args:
                        u.SystemLibrary.execute_console_command(world, "Shot", pc)
                return
            # Rain is still entering the cloth while the tempest transitions
            # to moonlight. Compare two points within the settled dry period.
            if offset < 29.1:
                return
            if last != len(pitches)+5:
                assert len(moisture) == 5 and max(moisture) > .15
                rain = coast.rain_at(pawn.get_actor_location(), now)
                assert rain < .001 and not gear.water_contact and gear.near_body
                assert gear.fabric_wetness < moisture[-1]-.005
                u.log(f"EMBODY_DRY rain={rain:.4f} moon={moisture[-1]:.3f} end={gear.fabric_wetness:.3f}")
                last = len(pitches)+5
                pc.toggle_view()
                return
            if offset < 29.65:
                return
        if stage >= len(pitches):
            spread = max(travel)-min(travel)
            u.log(f"EMBODY_SHOE samples={len(sampled)} span_cm={spread:.1f}")
            assert len(sampled)==len(pitches) and spread > 22 and not gear.near_body
            if island:
                island_hair(pawn,11)
                assert len(island_fields)==4
                assert len(returns)==(3 if weather else 2) and len(history)-returns[-1]>=6
                hidden = [row for row in history if row[0]]
                active = sum(b[1]-a[1] for a,b in zip(history,history[1:]) if b[0])
                assert .44*len(hidden)<active<.56*len(hidden), (active,len(hidden))
                if weather:
                    assert max(row[3] for row in hidden)>.15
                u.log(f"EMBODY_OCCLUDED frames={len(hidden)} steps={active} uploads=0 "
                      f"returns={len(returns)} wet_peak={max(row[3] for row in hidden):.4f}")
                assert max((row[2]-island_fields[0][2]).length() for row in island_fields)>.01
                assert pc.get_view_target()==pawn and not gear.near_body
                u.log("EMBODY_ISLAND PASS shared Wren, crown response, first person and return")
            finish(f"PASS samples={len(sampled)} shoe_span_cm={spread:.1f}")
            return
        if stage != last:
            last = stage
            if stage in (0, 8, 9, 10):
                pc.toggle_view()
            if stage == 3:
                key("+key W")
            if stage == 4:
                key("+key LeftShift")
            if stage == 5:
                key("+key SpaceBar")
            if stage == 6:
                key("-key SpaceBar")
                key("-key LeftShift")
            if stage == 7:
                key("-key W")
            pc.set_control_rotation(u.Rotator(roll=0, pitch=pitches[stage], yaw=0))
        near = stage not in (8, 10)
        if outfit:
            # Only the native camera path may fit the visible body.
            if t-.85*stage < .15:
                return
        else:
            frame = view.follow(pawn, 325., original, near, dt)
            arm.set_editor_property("target_arm_length", frame.arm_length, u.PropertyAccessChangeNotifyMode.NEVER)
            arm.set_editor_property("socket_offset", frame.socket_offset, u.PropertyAccessChangeNotifyMode.NEVER)
        assert pawn.mesh.get_editor_property("owner_no_see") == near
        if "-ExplorerPack" in args:
            assert gear.pack.get_editor_property("owner_no_see") == near
        assert bool(gear.near_body) == near
        if outfit:
            dress = pawn.get_component_by_class(u.ExplorerWardrobe)
            assert all(p.get_editor_property("owner_no_see") == near for p in (dress.cloak, dress.portrait))
            for p in (dress.tunic, dress.boots):
                assert not p.get_editor_property("owner_no_see")
                assert p.get_material(0).get_scalar_parameter_value("NearView") == float(near)
                assert p.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION
        if near:
            assert pawn.mesh.get_editor_property("visibility_based_anim_tick_option") == (
                u.VisibilityBasedAnimTickOption.ALWAYS_TICK_POSE_AND_REFRESH_BONES)
            proxy = gear.near_body
            assert proxy.get_editor_property("only_owner_see") and not proxy.get_editor_property("cast_shadow")
            assert proxy.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION
            if stage in (3,4):
                foot = proxy.get_socket_location("ball_l")
                travel.append((foot-pawn.get_actor_location()).x)
                if "-FingerStudy" in args and t-.85*stage > .25:
                    motion = pawn.get_component_by_class(u.ExplorerMotion)
                    assert abs(motion.get_editor_property("finger_ease")-(.85 if "-ExplorerOpenHands" in args else 0.))<.001
                    for side in ("l","r"):
                        wrist = pawn.mesh.get_socket_location("hand_"+side)
                        angle = []
                        for digit in ("index","middle","ring","pinky"):
                            a,b,c = [pawn.mesh.get_socket_location(f"{digit}_0{k}_{side}") for k in range(1,4)]
                            assert min((b-a).length(),(c-b).length())>.5
                            assert (c-proxy.get_socket_location(digit+"_03_"+side)).length()<.5
                            ab,bc = b-a,c-b
                            dot = (ab.x*bc.x+ab.y*bc.y+ab.z*bc.z)/(ab.length()*bc.length())
                            angle.append(f"{math.degrees(math.acos(min(1.,max(-1.,dot)))):.3f}")
                        x = (wrist-pawn.get_actor_location()).x
                        u.log(f"EMBODY_FINGERS t={t:.4f} side={side} x={x:.3f} bend={','.join(angle)}")
                assert (foot-pawn.mesh.get_socket_location("ball_l")).length() < .5
        else:
            assert pawn.mesh.get_editor_property("visibility_based_anim_tick_option") == evaluation
        if stage not in sampled and t-.85*stage > .54:
            delta = gs.get_player_camera_manager(world, 0).get_camera_location()-pawn.get_actor_location()
            u.log(f"EMBODY_EYE stage={stage} pitch={pitches[stage]} offset={delta} "
                  f"speed={pawn.get_velocity().length():.1f} near={near}")
            if near:
                assert abs(delta.z-72.49) < 3 and abs(delta.x-30.) < 2
            else:
                assert delta.length() > 180
            if island and not near:
                island_hair(pawn,stage)
            if "-ExplorerShots" in args:
                u.SystemLibrary.execute_console_command(world, "Shot", pc)
            sampled.add(stage)
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
