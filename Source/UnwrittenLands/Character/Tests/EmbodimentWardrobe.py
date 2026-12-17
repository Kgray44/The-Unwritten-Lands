"""Unattended, unsaved Windward fitting, movement and Five Faces route."""
import math
import time
import traceback

from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from EmbodimentFinish import ADAPTIVE, desired_finish, fitted_head
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().split()
portrait_override = desired_finish(u,args)
assert all(v in args for v in ("-unattended", "-Embodiment", "-ExplorerOutfit", "-ExplorerStride", "-FaceControls"))
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+135
start = None
done = False
last = -1
shots = 0
values = []
tensions = []
radii = []
visited = set()
mirror_step = -1
mirror_seen = []
detail, closeups, default_detail = [], [], []
# Camera moves are local measurements in this disposable test world.
# yaw from behind, distance cm, height relative to capsule, pitch, role
frames = [
    (155, 244, -5, -3, "Three-quarter"), (190, 233, -6, -2, "Front"),
    (167, 97, 43, -2, "Collar"), (188, 63, 55, 0, "Portrait"),
    (115, 72, 56, 0, "Profile"), (110, 101, -69, -6, "Boots"),
    (14, 234, -4, -4, "Back"), (15, 124, 4, -4, "Braid"),
    (150, 229, 3, -3, "Wave"), (168, 167, 30, -3, "Palm"),
    (203, 190, 24, -3, "Lower"), (117, 243, -5, -3, "Side"),
    (161, 235, -5, -3, "Base fabric"), (161, 235, -5, -3, "Road clothes"), (161, 235, -5, -3, "Full outfit"),
]


def finish(result):
    global done, deadline
    u.log("EMBODY_OUTFIT " + result)
    done = True
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global start, done, shots, last, first, arm, coast, origin, yaw, wet_peak, mirror_step, original_view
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
            raise RuntimeError("Wardrobe route timeout")
        world = editor.get_game_world()
        if not world:
            return
        pawn = gs.get_player_character(world, 0)
        now = gs.get_time_seconds(world)
        if not pawn or not pawn.get_controller() or now < 1.7:
            return
        pc = pawn.get_controller()
        gear = pawn.get_component_by_class(u.ExplorerGear)
        outfit = pawn.get_component_by_class(u.ExplorerWardrobe)
        motion = pawn.get_component_by_class(u.ExplorerMotion)
        assert gear and gear.has_sample and motion and outfit
        pieces = [outfit.tunic, outfit.boots, outfit.portrait, outfit.cloak]
        assert all(pieces), pieces

        def cmd(s):
            u.SystemLibrary.execute_console_command(world, s, pc)

        def camera(angle, distance, height, pitch):
            # Target offset is world space. Socket offset is relative to the boom.
            pc.set_control_rotation(u.Rotator(roll=0, pitch=pitch, yaw=angle))
            mode = u.PropertyAccessChangeNotifyMode.NEVER
            arm.set_editor_property("target_arm_length", distance, mode)
            arm.set_editor_property("socket_offset", u.Vector(0, 0, 0), mode)
            arm.set_editor_property("target_offset", u.Vector(0, 0, height), mode)

        def photo(label):
            global shots
            if "-CheckExplorerSeams" in args and outfit.tunic.is_visible() and outfit.cloak.is_visible():
                cmd(f"ExplorerSeamSurvey {shots}")
            if "-ExplorerShots" in args:
                u.log(f"EMBODY_TAKE {shots} {label}")
                cmd("Shot")
            shots += 1

        if start is None:
            start, first = now, pawn
            if "-ExplorerRidge" in args:
                assert outfit.tunic.get_skinned_asset().get_name()=="SK_RidgeTunic"
                u.log("EMBODY_REFIT PASS Ridge before fitting")
            origin = pawn.get_actor_location()
            yaw = pawn.get_actor_rotation().yaw
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            coast = gs.get_actor_of_class(world, u.Island)
            coast.set_editor_property("transition_seconds", 3.)
            pc.toggle_clean_view()
            assert coast.select_face(1)
            assert all(p.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION for p in pieces)
            if "-ExplorerRearEase" in args:
                assert outfit.get_editor_property("rear_shoulder_ease")==1.
                u.log("EMBODY_SLEEVE rear_ease=1.000")
            if portrait_override:
                fitted = outfit.portrait.get_editor_property("static_mesh").get_name()
                assert fitted==fitted_head(args),fitted
                u.log(f"EMBODY_CUT_MESH PASS active={fitted}")
                face = outfit.portrait.get_material(0)
                assert face.get_editor_property("parent").get_name() == portrait_override
                assert abs(face.get_scalar_parameter_value("BrowDensity")-.94) < .001
                assert abs(face.get_scalar_parameter_value("BrowHalfWidthCm")-.305) < .001
                label = portrait_override[2:-4].upper()
                if label in ("CHESTNUT","LARK"):
                    assert abs(face.get_scalar_parameter_value("CombContrast")-.86)<.001
                    enabled = "-ExplorerDrapeHair" in args or "-ExplorerFullHair" in args
                    gravity = outfit.get_editor_property("hair_gravity")
                    assert abs(gravity-(.86 if enabled else 0.))<.001
                    assert outfit.get_editor_property("fit_hair_at_jaw")==enabled
                    assert face.get_scalar_parameter_value("JawContact")==float(enabled)
                    u.log(f"EMBODY_DRAPE gravity={gravity:.3f} jaw={int(enabled)}")
                    if "-ExplorerFullHair" in args:
                        from EmbodimentHairField import record
                        record(u,outfit,-1)
                if label=="LINDEN":
                    assert abs(face.get_scalar_parameter_value("TempleInsetCm")-.52)<.001
                    assert abs(face.get_scalar_parameter_value("LockDiffusion")-1.)<.001
                u.log(f"EMBODY_{label} PASS finish, width and density")
            base = pawn.mesh.get_material(0)
            for name in ("HeadOn", "BootsOn", "TunicOn"):
                assert base.get_scalar_parameter_value(name) > .9
            assert outfit.cloth_steps > 0
            assert outfit.cloak.get_num_sections() == 1
            assert str(outfit.portrait.get_attach_socket_name()) == "head"
            u.log(f"EMBODY_FIT head={outfit.portrait.get_world_rotation()} actor={pawn.get_actor_rotation()} "
                  f"cloak={outfit.cloak.get_world_rotation()} head_cm={outfit.portrait.get_world_location()-origin}")
            assert (outfit.portrait.get_world_location()-pawn.mesh.get_socket_location("head")).length() < 2.
            ahead = pawn.get_actor_forward_vector()
            for part in (outfit.cloak, outfit.portrait):
                axis = part.get_forward_vector()
                assert axis.x*ahead.x+axis.y*ahead.y+axis.z*ahead.z > .5
            # Turn across the low sun for the static wardrobe comparison.
            pawn.set_actor_rotation(u.Rotator(yaw=yaw+110.), False)
            wet_peak = 0.
        assert first == pawn
        t = now-start
        assert 0 <= outfit.hem_wetness <= 1 and 0 <= outfit.shoulder_wetness <= 1
        assert outfit.hair_drift.length() <= 2.501
        assert math.isfinite(outfit.hem.length()) and outfit.hem.length() < 170
        assert outfit.hem.z < -32., outfit.hem
        assert (outfit.boots.get_socket_location("ball_l")-pawn.mesh.get_socket_location("ball_l")).length() < .5
        assert abs(outfit.boots.get_material(0).get_scalar_parameter_value("BootWetness")-gear.boot_wetness) < .001
        if detail:
            # The camera has already passed the normal fitting and pose.
            # Hold the actual inspection lens and change only one control at a time.
            mat = outfit.portrait.get_material(0)
            idx = len(detail)-1
            looks = ("reset", "eyes 44615b", "skin 845944", "hair 824223",
                     "cut 1.80 0.63 1.42", "style 845944 44615b 824223 1.80 0.63 1.42", "reset")
            if idx==len(looks):
                cmd("Input.-key RightMouseButton")
                cmd("Wanderer follow")
                a0, s0, r0 = original_view
                assert abs(arm.get_editor_property("target_arm_length")-a0)<.01
                assert (arm.get_editor_property("socket_offset")-s0).length()<.01
                assert abs(pc.get_control_rotation().yaw-r0.yaw)<.01
                u.log("EMBODY_DETAIL_VIEW PASS portrait, detail, return to the original follow camera")
                finish(f"PASS hair frames={shots} rain_peak={max(values):.3f} end={values[-1]:.3f} details={idx}")
                return
            elapsed = now-detail[-1]
            if elapsed < (2. if idx==0 else .88):
                return
            if len(closeups)==idx:
                cmd("Wanderer reset")
                cmd("Wanderer "+looks[idx])
                closeups.append(now)
                return
            if now-closeups[-1]<.48:
                return
            # Follow the material clock. Preserve the live blink animation
            # and let the eyelids reopen before photographing the swatches.
            phase_s = (now+mat.get_vector_parameter_value("Gaze").b)%13.7
            if min(abs(phase_s-t) for t in (2.17,5.48,5.81,10.93))<.28:
                return
            fov = pawn.get_component_by_class(u.CameraComponent).get_editor_property("field_of_view")
            assert abs(fov-45.)<1. and pc.get_view_target()==pawn
            colors = tuple(tuple(round(getattr(mat.get_vector_parameter_value(label),c),5) for c in "rgb")
                           for label in ("IrisColor","SkinTone","HairColor"))
            cut = (round(mat.get_scalar_parameter_value("TipLengthCm"),3),
                   round(mat.get_scalar_parameter_value("RainClumping"),3),
                   round(outfit.appearance.hair_response,3))
            sample = colors+(cut,)
            if portrait_override in ADAPTIVE:
                turn = mat.get_vector_parameter_value("Gaze").a
                assert abs(math.degrees(turn)-outfit.convergence_degrees)<.001
                assert abs(turn-math.atan(3.046/69.))<.001
                assert abs(.3175+mat.get_vector_parameter_value("FaceMotion").b-outfit.pupil_radius)<.0001
                u.log(f"EMBODY_FOCUS frame={idx} radius={outfit.pupil_radius:.4f} turn={math.degrees(turn):.4f}")
            if "-ExplorerSienna" in args and idx in (0,6):
                ref = tuple(((c/255.+.055)/1.055)**2.4 for c in (153,111,84))
                assert all(abs(x-y)<.0001 for x,y in zip(ref,colors[1])),colors
                assert colors[0]==(.062,.048,.023) and colors[2]==(.033,.016,.009)
                u.log(f"EMBODY_SIENNA detail={idx} skin=996f54 hazel and chestnut")
            if idx==0:
                default_detail.append(sample)
            different = [k for k,(v,w) in enumerate(zip(sample,default_detail[0])) if v!=w]
            expected = [0,1,2,3] if idx==5 else [idx-1] if 1<=idx<=4 else []
            assert different==expected, (idx,different)
            if idx in (4,5):
                assert cut==(1.8,.63,1.42)
            pos = gs.get_player_camera_manager(world,0).get_camera_location()-pawn.get_actor_location()
            span = math.hypot(pos.x,pos.y)
            assert abs(span-69.)<2. and 50.<pos.z<74.,pos
            u.log(f"EMBODY_LENS frame={idx} horizontal_cm={span:.3f} height_cm={pos.z:.3f}")
            u.log(f"EMBODY_DETAIL frame={idx} fov={fov:.2f} phase={phase_s:.3f} action={looks[idx]} values={sample}")
            cmd("Shot")
            detail.append(now)
            return

        if "-FittingMirror" in args:
            assert "-ExplorerBody" in args and "-PortraitStudy" in args
            # Preview changes on the same local camera, at the settled coast.
            # Keep each test independent and restore the defaults before rain.
            def arm_length():
                return arm.get_editor_property("target_arm_length")

            def close_up():
                assert abs(arm_length()-99.) < .01
                assert abs(arm.get_editor_property("socket_offset").z-57.) < .01
                assert pc.get_view_target() == pawn

            if mirror_step < 0:
                if "-ExplorerDetail" in args:
                    # A preview reset must restore the live fitting, even
                    # if the authority selected a different look earlier.
                    def snapshot(look):
                        return tuple(round(x,5) for color in (look.skin_tone,look.iris_color,look.hair_color)
                                     for x in (color.r,color.g,color.b)) + (
                                         look.tip_length_cm,look.rain_clumping,look.hair_response)
                    attire = pawn.get_component_by_class(u.ExplorerAttire)
                    before = snapshot(outfit.appearance)
                    active = outfit.appearance.copy()
                    active.skin_tone = u.LinearColor(.22,.12,.08,1.)
                    active.iris_color = u.LinearColor(.03,.07,.045,1.)
                    active.hair_color = u.LinearColor(.04,.03,.015,1.)
                    active.tip_length_cm,active.rain_clumping,active.hair_response = .76,.57,1.31
                    assert attire.choose_appearance(pc,active)
                    cmd("Wanderer style 845944 44615b 824223 1.8 0.63 1.42")
                    assert snapshot(outfit.appearance)!=snapshot(active)
                    cmd("Wanderer reset")
                    assert snapshot(outfit.appearance)==snapshot(active)
                    assert attire.restore_appearance(pc)
                    assert snapshot(outfit.appearance)==before
                    u.log("EMBODY_STYLE PASS active fitting and authored appearance restored")
                original_view = (arm_length(), arm.get_editor_property("socket_offset").copy(),
                                 pc.get_control_rotation().copy())
                assert original_view[0] > 140
                if "-ExplorerDetail" in args:
                    a0,s0,r0 = original_view
                    cmd("Wanderer detail")
                    assert abs(arm_length()-69.)<.01
                    mode = u.PropertyAccessChangeNotifyMode.NEVER
                    arm.set_editor_property("target_arm_length",134.,mode)
                    pc.set_control_rotation(u.Rotator(yaw=r0.yaw+37.))
                    cmd("Wanderer follow")
                    assert abs(arm_length()-134.)<.01
                    assert abs((pc.get_control_rotation().yaw-r0.yaw-37.+180.)%360.-180.)<.01
                    arm.set_editor_property("target_arm_length",a0,mode)
                    arm.set_editor_property("socket_offset",s0,mode)
                    pc.set_control_rotation(r0)
                    u.log("EMBODY_EXTERNAL PASS detail yielded to the newer camera and aim")
                cmd("Wanderer portrait")
                close_up()
                cmd("Input.+key RightMouseButton")
                mirror_step = 0
            if t < 3.6:
                return
            tests = ("reset", "eyes 44615b", "skin 845944", "hair 824223", "reset")
            if mirror_step < len(tests):
                if t < 3.6+mirror_step*1.15:
                    return
                if mirror_step == len(mirror_seen):
                    cmd("Wanderer reset")
                    cmd("Wanderer "+tests[mirror_step])
                    mirror_seen.append(now)
                if now-mirror_seen[-1] > .65:
                    close_up()
                    pos = gs.get_player_camera_manager(world, 0).get_camera_location()-pawn.get_actor_location()
                    assert 88. < math.hypot(pos.x,pos.y) < 108. and 47. < pos.z < 76., pos
                    u.log(f"EMBODY_MIRROR frame={mirror_step} command={tests[mirror_step]} camera={pos}")
                    if "-ExplorerShots" in args:
                        cmd("Shot")
                    mirror_step += 1
                return
            if mirror_step == 5:
                cmd("Input.-key RightMouseButton")
                cmd("Wanderer follow")
                a0, s0, r0 = original_view
                assert abs(arm_length()-a0) < .01 and (arm.get_editor_property("socket_offset")-s0).length() < .01
                assert abs(pc.get_control_rotation().yaw-r0.yaw) < .01
                cmd("Wanderer portrait")
                close_up()
                pc.toggle_view()
                mirror_seen.append(now)
                mirror_step = 6
                return
            if mirror_step == 6:
                if now-mirror_seen[-1] < .5:
                    return
                assert arm_length() < .01 and gear.near_body
                cmd("Wanderer portrait")
                cmd("Wanderer detail")
                assert arm_length() < .01
                pc.toggle_view()
                mirror_seen.append(now)
                mirror_step = 7
                return
            if mirror_step == 7:
                if now-mirror_seen[-1] < .6:
                    return
                assert not gear.near_body and abs(arm_length()-original_view[0]) < .01
                assert (arm.get_editor_property("socket_offset")-original_view[1]).length() < .01
                u.log("EMBODY_MIRROR PASS five looks, follow restore and view switch")
                mirror_step = 8
                start = now
                t = 0.
        if "-PortraitStudy" in args:
            mat = outfit.portrait.get_material(0)
            if last == -1:
                # Exercise all the live parameters and then put the original
                # settings back on this pawn before the first capture.
                original = outfit.appearance.copy()
                other = outfit.appearance.copy()
                other.skin_tone = u.LinearColor(.25, .13, .087, 1.)
                other.iris_color = u.LinearColor(.04, .09, .10, 1.)
                other.hair_color = u.LinearColor(.12, .04, .01, 1.)
                other.tip_length_cm = 1.8
                other.rain_clumping = .48
                other.hair_response = .68
                for look in (other, original):
                    outfit.set_appearance(look)
                    for label, color in (("SkinTone",look.skin_tone), ("IrisColor",look.iris_color),
                                         ("HairColor",look.hair_color)):
                        actual = mat.get_vector_parameter_value(label)
                        for c in "rgb":
                            assert abs(getattr(actual,c)-getattr(color,c)) < .001
                    assert abs(mat.get_scalar_parameter_value("TipLengthCm")-look.tip_length_cm) < .001
                    assert abs(mat.get_scalar_parameter_value("RainClumping")-look.rain_clumping) < .001
                    assert abs(outfit.appearance.hair_response-look.hair_response) < .001
                for action, param in (("skin","SkinTone"), ("hair","HairColor"), ("eyes","IrisColor")):
                    cmd("Wanderer "+action+" 804020")
                    swatch = mat.get_vector_parameter_value(param)
                    assert abs(swatch.r-.21586) < .001 and abs(swatch.b-.01444) < .001
                    cmd("Wanderer "+action+" invalid")
                    assert abs(mat.get_vector_parameter_value(param).r-swatch.r) < .001
                def check_cut(length, clump, response):
                    assert abs(mat.get_scalar_parameter_value("TipLengthCm")-length) < .001
                    assert abs(mat.get_scalar_parameter_value("RainClumping")-clump) < .001
                    assert abs(outfit.appearance.hair_response-response) < .001
                for cut in ((-1,0,0),(2,1,2),(.88,.63,1.42)):
                    cmd("Wanderer cut "+' '.join(map(str,cut)))
                    check_cut(*cut)
                    assert abs(mat.get_vector_parameter_value("HairColor").r-.21586) < .001
                for bad in ("1 1", "1 1 .", "1.0 too 1", "1 0 2.1", "2.1 0 1", "1 -1 1", "1 1 1 1"):
                    cmd("Wanderer cut "+bad)
                    check_cut(.88,.63,1.42)
                cmd("Wanderer reset")
                check_cut(original.tip_length_cm,original.rain_clumping,original.hair_response)
                if "-ExplorerDetail" in args:
                    def palette():
                        return tuple(tuple(round(getattr(mat.get_vector_parameter_value(k),c),5) for c in "rgb")
                                     for k in ("SkinTone","IrisColor","HairColor"))
                    start_colors = palette()
                    for setting in ("skin 845944","eyes 44615b","hair 824223"):
                        cmd("Wanderer "+setting)
                    combined = palette()
                    assert all(a!=b for a,b in zip(start_colors,combined))
                    cmd("Wanderer reset")
                    cmd("Wanderer style 845944 44615b 824223 1.8 0.63 1.42")
                    assert palette()==combined
                    check_cut(1.8,.63,1.42)
                    for invalid in ("aaaaaa zzzzzz 333333 0 1 1","112233 445566 778899 0 1 2.5",
                                    "111111 222222 444444 -1 0","111111 222222 333333 0 0 1 1"):
                        cmd("Wanderer style "+invalid)
                        assert palette()==combined
                        check_cut(1.8,.63,1.42)
                    cmd("Wanderer reset")
                    assert palette()==start_colors
                    check_cut(original.tip_length_cm,original.rain_clumping,original.hair_response)
                    u.log("EMBODY_STYLE PASS combined look equals single edits, malformed edits ignored, restored")
                u.log("EMBODY_CUT PASS length, rain, wind, invalid settings and reset")
                for label, expected in (("SkinTone", original.skin_tone), ("IrisColor", original.iris_color),
                                        ("HairColor", original.hair_color)):
                    assert abs(mat.get_vector_parameter_value(label).r-expected.r) < .001
                for choice, mask in (("base",0), ("road",3), ("outfit",7)):
                    cmd("Wanderer "+choice)
                    assert pawn.get_component_by_class(u.ExplorerAttire).worn == mask
                u.log("EMBODY_HAIR PASS live edits, swatches, wardrobe changes and restore")
            phase = int(t/6.)
            local = t-6.*phase
            if phase >= 4:
                assert shots == 16 and len(values) == 16
                assert values[0] < .05 and values[11] > .55 and values[15] < values[11]
                # Keep the weather sampling at the same server times as the
                # original study. An extra six-second pose before rain can
                # move the camera sampling outside the passing storm.
                if "-PortraitPose" in args:
                    assert "-FittingMirror" in args and "-ExplorerExpression" in args
                    posture = pawn.get_component_by_class(u.ExplorerExpression)
                    if mirror_step == 8:
                        cmd("Wanderer pose")
                        mirror_seen.append(now)
                        mirror_step = 9
                        return
                    assert pc.get_view_target() == pawn and abs(arm_length()-47.) < .01
                    elapsed = now-mirror_seen[-1]
                    if mirror_step == 9:
                        if elapsed < 1.15:
                            return
                        assert posture.expression.gesture == u.ExplorerGesture.PORTRAIT
                        assert posture.expression.partner is None
                        assert outfit.greeting_smile > .85
                        if "-ExplorerShots" in args:
                            cmd("Shot")
                        mirror_step = 10
                        return
                    if elapsed < 6.55:
                        return
                    assert posture.can_express() and outfit.greeting_smile < .04
                    u.log("EMBODY_POSE PASS held smile and automatic release with portrait camera retained")
                if "-ExplorerClassicPortrait" not in args:
                    if portrait_override in ADAPTIVE:
                        assert len(radii)==16 and max(radii[8:12])>min(radii[:4])+.015, radii
                        assert radii[-1]<max(radii[8:12])-.01, radii
                        u.log(f"EMBODY_PUPILS PASS sun={radii[0]:.4f} storm={max(radii[8:12]):.4f} end={radii[-1]:.4f}")
                    assert max(tensions[8:12]) > .07 and tensions[-1] < max(tensions[8:12]), tensions
                    u.log(f"EMBODY_LIDS PASS peak={max(tensions):.3f} end={tensions[-1]:.3f}")
                if "-ExplorerDetail" in args:
                    assert "-ExplorerShots" in args and "-PortraitPose" in args
                    # Return the arm from the weather sampling angles to
                    # normal follow, then use only the solo game controls.
                    a0, s0, r0 = original_view
                    camera(r0.yaw,a0,0.,r0.pitch)
                    arm.set_editor_property("socket_offset",s0,u.PropertyAccessChangeNotifyMode.NEVER)
                    cmd("Wanderer detail")
                    assert abs(arm_length()-69.)<.01
                    cmd("Wanderer portrait")
                    close_up()
                    cmd("Wanderer detail")
                    assert abs(arm_length()-69.)<.01
                    assert (arm.get_editor_property("socket_offset")-u.Vector(0,0,58)).length()<.01
                    assert abs((pc.get_control_rotation().yaw-pawn.get_actor_rotation().yaw-183.+180.)%360.-180.)<.01
                    cmd("Input.+key RightMouseButton")
                    cmd("r.ScreenPercentage 145")
                    detail.append(now)
                    return
                finish(f"PASS hair frames={shots} rain_peak={max(values):.3f} end={values[-1]:.3f}")
                return
            if phase != last:
                last = phase
                assert coast.select_face((1, 2, 3, 1)[phase])
            k = shots-phase*4
            if k < 4:
                camera(yaw+110.+(188, 164, 127, 188)[k], (47, 57, 65, 47)[k], 58, 0)
                if local > 3.74+k*.61:
                    assert abs(mat.get_scalar_parameter_value("HairWetness")-outfit.hair_wetness)<.001
                    if "-ExplorerClassicPortrait" not in args:
                        expected = fitted_head(args) if "-ExplorerBriar" in args else "SM_WindwardFace"
                        assert outfit.portrait.get_editor_property("static_mesh").get_name() == expected
                        control = mat.get_vector_parameter_value("FaceMotion")
                        assert 0. <= outfit.lid_tension <= .191 and abs(control.r-outfit.lid_tension)<.001
                        assert abs(control.g) < .001
                        tensions.append(control.r)
                        if portrait_override in ADAPTIVE:
                            radius = outfit.pupil_radius
                            assert .2379<=radius<=.4481 and abs(.3175+control.b-radius)<.0001
                            assert outfit.convergence_degrees<.04
                            radii.append(radius)
                            u.log(f"EMBODY_PUPIL phase={phase} angle={k} radius={radius:.4f} sun={outfit.sun_exposure:.4f}")
                    values.append(outfit.hair_wetness)
                    a, b = (mat.get_vector_parameter_value(x) for x in ("TempleL","TempleR"))
                    assert all(math.isfinite(getattr(s,c)) for s in (a,b) for c in "rgb")
                    u.log(f"EMBODY_LOCKS phase={phase} wet={values[-1]:.3f} drift={outfit.hair_drift.length():.3f} "
                          f"temples_x={a.r:.3f},{b.r:.3f} sun={outfit.sun_exposure:.3f}")
                    photo(f"Hair {phase} angle {k}")
            return
        beat = .93
        index = int(t/beat)
        if index < len(frames):
            if index != last:
                last = index
                a, d, z, p, label = frames[index]
                camera(yaw+110.+a, d, z, p)
                if index >= 12:
                    attire = pawn.get_component_by_class(u.ExplorerAttire)
                    assert attire.wear(pc, index > 12, index > 12, index == 14)
                    base = pawn.mesh.get_material(0)
                    assert outfit.portrait.is_visible() and base.get_scalar_parameter_value("HeadOn") == 1.
                    assert outfit.cloak.is_visible() == (index == 14)
                    for part, name in ((outfit.tunic,"TunicOn"), (outfit.boots,"BootsOn")):
                        assert part.is_visible() == (index > 12)
                        assert base.get_scalar_parameter_value(name) == float(index > 12)
                if index == 8 and "-ExplorerExpression" in args:
                    action = pawn.get_component_by_class(u.ExplorerExpression)
                    assert action.perform_gesture(pc, u.ExplorerGesture.WAVE)
            if t-beat*index > .67 and shots == index:
                photo(frames[index][4])
            return
        if "-FitOnly" in args:
            assert shots == len(frames)
            finish(f"PASS fitting only frames={shots}")
            return
        t -= len(frames)*beat
        phase = int(t/6.)
        local = t-6.*phase
        if phase >= 5:
            assert len(visited) == 5 and wet_peak > .25 and outfit.hem_wetness < wet_peak
            assert max(v[0] for v in values)-min(v[0] for v in values) > 12
            assert max(v[1] for v in values) > 1. and max(v[2] for v in values) > .3
            assert motion.support_checks >= motion.contacts > 5 and outfit.cloth_steps > 1700
            assert motion.last_support_normal.z > .5
            lean = max(abs(v[3]) for v in values)
            bank = max(abs(v[4]) for v in values)
            assert .35 < lean <= 10. and .2 < bank <= 6.
            u.log(f"EMBODY_BALANCE max_pitch={lean:.2f} max_roll={bank:.2f}")
            assert shots == len(frames)+35
            finish(f"PASS frames={shots} steps={outfit.cloth_steps} checks={motion.support_checks} contacts={motion.contacts} "
                   f"max_wet={wet_peak:.3f} end={outfit.hem_wetness:.3f}")
            return
        if phase not in visited:
            visited.add(phase)
            assert coast.select_face(phase)
            if phase == 0:
                pawn.set_actor_rotation(u.Rotator(yaw=yaw), False)
                cmd("Input.+key W")
            if phase == 1:
                cmd("Input.+key LeftShift")
            if phase == 2:
                cmd("Input.-key LeftShift")
            if phase == 4:
                cmd("Input.-key W")
        if phase == 1 and 3.92 < local < 4.27:
            cmd("Input.+key SpaceBar")
        elif phase == 1 and 4.27 <= local < 4.6:
            cmd("Input.-key SpaceBar")
        camera(yaw+(t*45 if phase < 4 else min(180.,local*33.)), 256, 6, -6)
        wet_peak = max(wet_peak, outfit.hem_wetness)
        values.append((outfit.hem.x, outfit.hair_drift.length(), outfit.sun_exposure, motion.torso_pitch, motion.torso_roll))
        k = shots-len(frames)-7*phase
        if 0 <= k < 7 and local >= 3.46+k*.34:
            if k == 3:
                u.log(f"EMBODY_WOOL phase={phase} hem={outfit.hem} steps={outfit.cloth_steps} "
                      f"rain={coast.rain_at(pawn.get_actor_location(),now):.3f} "
                      f"shoulder={outfit.shoulder_wetness:.3f} wet={outfit.hem_wetness:.3f} "
                      f"sun={outfit.sun_exposure:.3f} dry={outfit.dry_rate:.4f} "
                      f"hair_cm={outfit.hair_drift.length():.2f} speed={motion.speed:.1f}")
            photo(f"Weather {phase+1} frame {k+1}")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
