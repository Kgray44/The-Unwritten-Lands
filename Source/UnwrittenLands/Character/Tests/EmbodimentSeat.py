"""Grounded rest on the disposable course. No world, bindings or saved views changed."""
import math
import time
import traceback

import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-Embodiment","-ExplorerCourse","-ExplorerSoleStudy","-ExplorerOutfit",
        "-ExplorerExpression","-ExplorerBody","-ExplorerRequests","-CheckExplorerSeams",
        "-CheckExplorerBoots","-WaymarkTest","-RenderOffscreen","-unattended","-benchmark","-fps=24"} <= args
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
G = u.ExplorerGesture
reel = "-SeatReel" in args
reading = "-ExplorerReading" in args
reel_frames = 490 if reading else 312
deadline = time.monotonic()+150.
done = False
first = None
places = (("downhill",3270,18000,16036,0),("uphill",3270,18000,16036,180),
          ("across",3270,18000,16036,90),("raised",2980,18000,16072,0),
          ("ledge",2000,18746,16000,90),
          ("wall",3827,18000,16000,0),("step",2545,18000,16000,0),
          ("flat",2000,18000,16000,0))
stage = -1
index = 0
mode = u.PropertyAccessChangeNotifyMode.NEVER
samples = 0
stills = (6,24,34,50,86,133,172,204,249,279,306,373)


def finish(result):
    global done, deadline
    u.log("EMBODY_EXPRESSION "+result)
    done = True
    deadline = time.monotonic()+8.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def place(pawn):
    global stage, index
    stage += 1
    index = -38
    name,x,y,z,yaw = places[stage]
    pawn.set_actor_location(u.Vector(x,y,z+half+8.),False,True)
    pawn.set_actor_rotation(u.Rotator(yaw=yaw),False)
    pc.set_control_rotation(u.Rotator(yaw=127.,pitch=-8.))
    u.log("EMBODY_SEAT placing "+name)


def tick(dt):
    global first, pc, half, index, last, origin, ref, stale, current, samples, pivot
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>=deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER player")
            return
        assert time.monotonic()<deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        now = gs.get_time_seconds(world)
        pawn = gs.get_player_character(world,0)
        radius = pawn.capsule_component.get_scaled_capsule_half_height()
        arm = pawn.get_component_by_class(u.SpringArmComponent)
        expr = pawn.get_component_by_class(u.ExplorerExpression)
        hands = pawn.get_component_by_class(u.ExplorerHands)
        dress = pawn.get_component_by_class(u.ExplorerWardrobe)
        if first is None:
            first, half, pc = pawn, radius, pawn.get_controller()
            assert hands and expr and dress and dress.boots.is_visible()
            pc.toggle_clean_view()
            pivot = arm.get_editor_property("target_offset").copy()
            arm.set_editor_property("socket_offset",u.Vector(0,0,0),mode)
            place(pawn)
            return
        assert pawn==first and radius==half and pawn.get_controller()==pc and pc.get_view_target()==pawn
        i = index
        index += 1
        if i<0:
            return
        assert pawn.character_movement.is_moving_on_ground()
        pos = pawn.get_actor_location()
        if i==0:
            assert expr.can_express() and abs(math.remainder(pawn.get_actor_rotation().yaw-places[stage][4],360.))<.1
            if places[stage][0] in ("ledge","wall","step"):
                assert not expr.perform_gesture(pc,G.SIT),places[stage]
                assert expr.expression.gesture==G.IDLE
                u.log("EMBODY_SEAT rejected "+places[stage][0])
                place(pawn)
                return
            origin = pos.copy()
        else:
            assert abs(now-last-1./24.)<.003,(i,now-last)
        last = now

        def cmd(name):
            u.SystemLibrary.execute_console_command(world,name,pc)

        drop = expr.seated_amount()
        def bone(name):
            return pawn.mesh.get_socket_location(name)
        pelvis = bone("pelvis")
        lengths = [(bone(a+"_"+s)-bone(b+"_"+s)).length() for s in ("l","r")
                   for a,b in (("thigh","calf"),("calf","foot"),("upperarm","lowerarm"),("lowerarm","hand"))]
        if i==0:
            ref = lengths
            assert min(ref)>15.,ref
        assert max(abs(a-b) for a,b in zip(lengths,ref))<.15,(i,ref,lengths)
        if places[stage][0]!="flat":
            name,x,y,z,yaw = places[stage]
            walk = name in ("downhill","uphill")
            if i<=56 or not walk:
                assert (pos-origin).length()<.5
                assert abs(math.remainder(pawn.get_actor_rotation().yaw-yaw,360.))<.1
            if i==0:
                assert hands.request_sit() and expr.expression.gesture==G.SIT
                current = expr.expression.ticket.copy()
            if 45<=i<=56:
                ground = expr.expression.focus_point
                up = expr.seated_normal()
                nx = .24 if name!="raised" else 0.
                assert abs(up.x-nx/math.hypot(1.,nx))<.003 and abs(up.y)<.003 and up.z>.96,up
                assert abs(ground.z-z)<.5 and drop>.999,(name,ground,drop)
                def height(point):
                    d = point-ground
                    return d.x*up.x+d.y*up.y+d.z*up.z
                assert abs(height(pelvis)-14.5)<.25,(name,height(pelvis))
                feet = [height(bone("foot_"+side)) for side in ("l","r")]
                wrist = height(bone("hand_r"))
                assert all(1.<h<22. for h in feet) and 0.<wrist<14.,(name,feet,wrist)
                if i==52:
                    u.log(f"EMBODY_SUPPORT {name} normal={up} hips={height(pelvis)} feet={feet} brace={wrist}")
                    cmd(f"ExplorerSoleSurvey {600+stage} 52")
                    if not reel:
                        cmd("Shot")
            if i==56:
                if walk:
                    pc.set_control_rotation(u.Rotator(yaw=yaw,pitch=-12.))
                    cmd("Input.+key W")
                else:
                    assert hands.request_stand(current) and not hands.request_stand(current)
            if walk and i==60:
                cmd("Input.-key W")
                along = (pos.x-origin.x)*(1. if name=="downhill" else -1.)
                assert along>3. and expr.expression.gesture==G.IDLE and 0.<drop<1.,(name,along,drop)
                u.log(f"EMBODY_WALKOUT {name} forward={along:.3f} phase={drop:.4f}")
            if i==75:
                assert expr.expression.gesture==G.IDLE and drop==0. and not hands.request_stand(current)
                place(pawn)
            return
        if i<=452:
            assert (pos-origin).length()<.5 and abs(pawn.get_actor_rotation().yaw)<.1,(pos,origin)
        if i<312:
            t = min(1.,max(0.,(i-52.)/192.))
            pc.set_control_rotation(u.Rotator(yaw=127.-323.*t*t*(3.-2.*t),pitch=-8.-6.*drop))
            arm.set_editor_property("target_arm_length",160.-21.*drop,mode)
            arm.set_editor_property("target_offset",u.Vector(0.,0.,-5.-44.*drop),mode)
            if i==12:
                assert hands.request_sit() and not hands.request_sit()
                assert expr.expression.gesture==G.SIT
                stale = expr.expression.ticket.copy()
                if reading:
                    assert expr.preview_reading(False)
            if reading and "-ReadingFirst" in args and 70<=i<=192:
                arm.set_editor_property("target_offset",pivot,mode)
                pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-41.))
                if i in (70,192):
                    pc.toggle_view()
                if 90<=i<185:
                    eye = gs.get_player_camera_manager(world,0).get_camera_location()-pos
                    assert dress.portrait.get_editor_property("owner_no_see")
                    u.log(f"WREN_EYE i={i} xyz={eye} turn={expr.reading_turn():.4f}")
            if reading and 75<=i<=225:
                if i==116:
                    assert 0.<expr.reading_turn()<1.
                if i>=145:
                    assert expr.reading_turn()==1.
            if 54<=i<=262:
                assert drop>.999 and abs(pelvis.z-16014.5)<.2,(i,drop,pelvis)
                assert abs(pelvis.x-1984.)<.2 and abs(pelvis.y-18000.)<.2
                tips = [bone(digit+"_03_r").z-16000. for digit in ("thumb","index","middle","ring","pinky")]
                assert all(math.isfinite(h) for h in tips)
                u.log(f"EMBODY_BRACE i={i} distal_cm="+",".join(f"{x:.3f}" for x in tips))
            if reading and i==309:
                assert expr.reading_turn()==-1.
            if i==309:
                assert expr.expression.gesture==G.IDLE and drop==0. and not hands.request_stand(stale)
            points = u.ProceduralMeshLibrary.get_section_from_procedural_mesh(dress.cloak,0)[0]
            assert len(points)==2139
            low = min(p.z for p in points)+dress.cloak.get_world_location().z-16000.
            assert math.isfinite(low)
            u.log(f"EMBODY_SITTING i={i} drop={drop:.4f} pelvis={pelvis.z-16000.:.3f} "
                  f"hand={bone('hand_r').z-16000.:.3f} wool={low:.3f}")
            if i%3==0 or 12<=i<=54 or 263<=i<=300:
                cmd(f"ExplorerSeamSurvey {i}")
                cmd(f"ExplorerSoleSurvey 0 {i}")
        elif i==312:
            arm.set_editor_property("target_offset",pivot,mode)
            pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-30.))
            assert hands.request_sit() and expr.expression.gesture==G.SIT
            current = expr.expression.ticket.copy()
            assert not hands.request_stand(stale)
            if reading:
                assert expr.preview_reading(True)
        elif i==355:
            assert drop>.999
            pc.toggle_view()
        elif i==373:
            cam = gs.get_player_camera_manager(world,0).get_camera_location()-pos
            u.log(f"EMBODY_SEAT first eye={cam}")
            assert dress.portrait.get_editor_property("owner_no_see") and dress.cloak.get_editor_property("owner_no_see")
            assert abs(cam.z+3.51)<3. and abs(cam.x-30.)<2.,cam
            if reading:
                assert expr.reading_turn()>=0. and drop>.999
        elif i==377 and reading:
            assert expr.reading_turn()==-1. and drop>.999
        elif i==379:
            assert hands.request_stand(current) and not hands.request_stand(current)
        elif i==396:
            cam = gs.get_player_camera_manager(world,0).get_camera_location()-pos
            assert expr.expression.gesture==G.IDLE and drop==0. and abs(cam.z-72.49)<3.,cam
            pc.toggle_view()
        elif i==406:
            assert hands.request_sit() and expr.expression.gesture==G.SIT
        elif i==452:
            assert drop>.999
            cmd("Input.+key W")
        elif i==456:
            assert pawn.get_velocity().length()>30. and expr.expression.gesture==G.IDLE
            assert not expr.perform_gesture(pc,G.SIT)
        elif i==470:
            cmd("Input.-key W")
            assert drop==0. and pos.x>origin.x+35.
        elif i==502:
            assert pawn.get_velocity().length()<1. and expr.can_express()
            assert samples==(reel_frames if reel else len(stills))
            cmd("Wanderer sit")
            assert expr.expression.gesture==G.SIT
            cmd("Wanderer stand")
            assert expr.expression.gesture==G.IDLE
            if reel:
                u.log(f"EMBODY_FILM PASS seat {reel_frames} frames")
            finish("ROUTE seat downhill uphill across raised ledge wall step timed rise first person stand movement preview")
            return
        if (i<reel_frames if reel else i in stills):
            cmd("Shot")
            samples += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


token = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
