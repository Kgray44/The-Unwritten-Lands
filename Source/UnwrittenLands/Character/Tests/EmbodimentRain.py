"""Solo gameplay fitting on Windward, fixed 24 Hz. Regular island outfit.

No haircut, material, motion or clothing override. The only posed camera
moves are the closer rear view and the last orbit. Capture a normal sprint,
a jump, a squall and a turn with the actual wind at the wearer's back.
"""
import math
from pathlib import Path
import sys
import time
import traceback

import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
from EmbodimentFinish import fitting_color
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line().lower().split()
assert {"-unattended","-waymarktest","-benchmark","-fps=24","-islandoutfit","-facecontrols"}<=set(args)
assert "-embodiment" not in args and "-classicwalker" not in args
if "-checkexplorerdye" in args:
    assert {"-checkexplorerboots","-checkexplorerseams","-checkexplorermantle"}<=set(args)
if "-checkexplorersheet" in args:
    assert {"-checkexplorerboots","-checkexplorerseams","-checkexplorermantle"}<=set(args)
    from EmbodimentFolds import survey
stride = "-capestride" in args
jump = 117 if stride else 53
stop = 151 if stride else 87
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
gs = u.GameplayStatics
deadline = time.monotonic()+145.
done = False
index = -72
first = None
records = []


def finish(result):
    global done,deadline
    u.log("EMBODY_FILM "+result)
    deadline = time.monotonic()+9.
    done = True
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global done,index,first,last,coast,arm,yaw,original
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
            raise RuntimeError("Outfit film timeout")
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.7:
            return
        pawn = gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        now = gs.get_time_seconds(world)
        # Streaming can trigger extra Slate updates before the next
        # PIE world tick. Never issue another input or Shot for that time.
        if first is not None and now==last:
            return
        pc = pawn.get_controller()
        dress = pawn.get_component_by_class(u.ExplorerWardrobe)
        gear = pawn.get_component_by_class(u.ExplorerGear)
        assert gear and gear.has_sample and dress and dress.tunic and dress.cloak
        face = dress.portrait.get_material(0)
        coat = dress.tunic.get_material(0)

        def cmd(text):
            u.SystemLibrary.execute_console_command(world,text,pc)

        if first is None:
            assert dress.tunic.get_skinned_asset().get_name()=="SK_RidgeTunic"
            assert dress.portrait.get_editor_property("static_mesh").get_name()=="SM_WrenFace"
            assert face.get_editor_property("parent").get_name()=="M_ChestnutFace"
            assert face.get_scalar_parameter_value("UseHairFlow")==1.
            first = pawn
            arm = pawn.get_component_by_class(u.SpringArmComponent)
            original = arm.get_editor_property("target_arm_length")
            coast = gs.get_actor_of_class(world,u.Island)
            coast.set_editor_property("transition_seconds",1.5)
            assert coast.select_face(1)
            pc.toggle_clean_view()
            yaw = pawn.get_actor_rotation().yaw
            pc.set_control_rotation(u.Rotator(yaw=yaw,pitch=-6.))
            u.log(f"EMBODY_FOLLOW Wren Ridge Welt normal_cm={original:.1f}")
        assert first==pawn and pc.get_view_target()==pawn
        if index>=312:
            assert len(records)==312
            speed,airborne,backflow,hair,coat_wet,hem,shade,red = zip(*records)
            assert max(speed)>450. and max(airborne)>100.
            assert min(hair)<.08 and max(hair)>.42 and hair[-1]<max(hair)
            assert max(coat_wet)>.22 and max(hem)>.2
            assert min(shade)<max(shade)*.79 and min(red)<max(red)*.85
            assert max(backflow[168:225])>1.
            finish(f"PASS regular frames=312 wet_peak={max(hair):.4f} wet_end={hair[-1]:.4f} "
                   f"cloth_peak={max(coat_wet):.4f} hem_peak={max(hem):.4f} "
                   f"into_back={max(backflow[168:225]):.3f} m/s")
            return
        if index==-1:
            cmd("Input.+key W")
        if index==23:
            cmd("Input.+key LeftShift")
        if index==jump:
            cmd("Input.+key SpaceBar")
        if index==jump+6:
            cmd("Input.-key SpaceBar")
        if index==stop:
            cmd("Input.-key LeftShift")
            cmd("Input.-key W")
        if index==87:
            assert coast.select_face(2)
        if index==230:
            assert coast.select_face(1)

        wind = coast.wind_at(now)
        if max(130,stop+6)<=index<=224:
            # Turn the stationary wearer in the direction of the gust.
            # Dry and wet colour values still come from the real garments.
            target = math.degrees(math.atan2(wind.y,wind.x))
            delta = (target-yaw+180.)%360.-180.
            yaw += max(-5.,min(5.,delta))
            pawn.set_actor_rotation(u.Rotator(yaw=yaw),False)
        if index>=max(104,stop):
            mode = u.PropertyAccessChangeNotifyMode.NEVER
            t = min(1.,(index-max(104,stop))/38.)
            t = t*t*(3.-2.*t)
            arc = min(1.,max(0.,(index-225)/72.))
            arc = arc*arc*(3.-2.*arc)
            distance = original+(155.-original)*t-39.*arc
            if stride or "-capeprofile" in args:
                # Keep the lower hem and the boots in view. Use the same
                # wearer, controls and weather as the normal rear survey.
                distance = original+(248.-original)*t
                arm.set_editor_property("target_arm_length",distance,mode)
                arm.set_editor_property("target_offset",u.Vector(0,0,5.*t),mode)
                pc.set_control_rotation(u.Rotator(yaw=yaw+38.*t+46.*arc,pitch=-6.+4.*t))
            else:
                arm.set_editor_property("target_arm_length",distance,mode)
                arm.set_editor_property("target_offset",u.Vector(0,0,24.*t+17.*arc),mode)
                pc.set_control_rotation(u.Rotator(yaw=yaw+155.*arc,pitch=-6.+4.*t))
        if index>=0:
            assert abs(now-last-1./24.)<.003, (index,now,last,now-last)
            assert not dress.cloak.get_editor_property("owner_no_see")
            assert dress.cloak.is_visible() and dress.tunic.is_visible()
            material = face.get_vector_parameter_value("HairColor")
            assert abs(fitting_color(face,"HairColor").r-dress.appearance.hair_color.r)<.0001
            assert abs(face.get_scalar_parameter_value("HairWetness")-dress.hair_wetness)<.001
            russet = coat.get_vector_parameter_value("Russet").r
            w = gear.fabric_wetness
            assert abs(russet-.276*(1.-.57*w*(2.-w)))<.001
            direction = pawn.get_actor_forward_vector()
            back = direction.x*wind.x+direction.y*wind.y
            speed = pawn.get_velocity()
            records.append((speed.length(),speed.z,back,dress.hair_wetness,w,dress.hem_wetness,material.r,russet))
            top = dress.get_hair_guide_offset(0)
            nape = dress.get_hair_guide_offset(168+5*24+12)
            v = dress.hem
            u.log(f"EMBODY_RAIN i={index} air={back:.3f} speed={speed.length():.2f} rise={speed.z:.2f} "
                  f"wet={dress.hair_wetness:.4f},{w:.4f},{dress.hem_wetness:.4f} "
                  f"red={material.r:.5f},{russet:.5f} hem={v.x:.3f},{v.y:.3f},{v.z:.3f} "
                  f"top={top.x:.4f},{top.y:.4f},{top.z:.4f} nape={nape.x:.4f},{nape.y:.4f},{nape.z:.4f}")
            if "-checkexplorerboots" in args:
                # Inspect actual submitted vertex positions, including
                # frames where wind presses the sheet against the wearer.
                section = u.ProceduralMeshLibrary.get_section_from_procedural_mesh(dress.cloak,0)
                points = section[0]
                assert len(points)==2139
                sheet = [(points[k].x,points[k].y,points[k].z) for k in range(441)]
                if "-checkexplorersheet" in args:
                    edge = []
                    for side in (0,20):
                        # Corner and its departure from a straight line
                        # through the last six segments of the side seam.
                        a,b,c = (sheet[21*j+side][0] for j in (14,17,20))
                        edge.extend((c,b-.5*(a+c)))
                    u.log(f"EMBODY_EDGE i={index} samples="+",".join(f"{v:.4f}" for v in edge))
                    # Convert the actual rendered panel back into socket
                    # space for comparison with earlier captures. Keep all
                    # triangle, ordering and clearance tests in mesh space.
                    axis = pawn.mesh.get_socket_location("upperarm_r")-pawn.mesh.get_socket_location("upperarm_l")
                    shoulders = math.degrees(math.atan2(axis.y,axis.x))-90.
                    relative = math.radians(dress.cloak.get_world_rotation().yaw-shoulders)
                    c,s = math.cos(relative),math.sin(relative)
                    if stride:
                        base = pawn.get_actor_transform().inverse_transform_location(dress.cloak.get_world_location())
                        angle = (shoulders-pawn.get_actor_rotation().yaw+180.)%360.-180.
                        first_row = [math.dist(sheet[k],sheet[k+21]) for k in range(21)]
                        u.log(f"EMBODY_STITCH i={index} cm="+",".join(f"{v:.4f}" for v in first_row))
                        u.log(f"EMBODY_SWING i={index} yaw={angle:.5f} origin={base.x:.4f},{base.y:.4f},{base.z:.4f}")
                    # Five vertical strips at equal material intervals.
                    # Curvature relative to each chord excludes rigid swing.
                    strips = (v for col in (0,5,10,15,20) for row in range(0,21,2)
                              for x,y,z in (sheet[row*21+col],)
                              for v in (c*x-s*y,s*x+c*y,z))
                    u.log(f"EMBODY_FALL i={index} strips="+",".join(f"{v:.3f}" for v in strips))
                    collisions,area = survey(sheet,list(section[1])[:2400])
                    first_pair = ",".join(map(str,collisions[0])) if collisions else "-"
                    u.log(f"EMBODY_FOLD i={index} pairs={len(collisions)} area={area:.6f} first={first_pair}")
                fall = min(sheet[k-21][2]-sheet[k][2] for k in range(21,441))
                span = min(sheet[k][1]-sheet[k-1][1] for k in range(1,441) if k%21)
                bend = sheet[220][0]-.5*(sheet[210][0]+sheet[230][0])
                if "-checkexplorersheet" in args:
                    # An upturned fold can be perfectly sound. Measure the
                    # actual depth separating overlapping rows as well.
                    gap = min(sheet[k-21][2]-sheet[k][2]+.74*(sheet[k-21][0]-sheet[k][0])
                              for k in range(21,441))
                    raised = sum(sheet[k][2]-sheet[k-21][2]>.25 for k in range(21,441))
                    u.log(f"EMBODY_LAYER i={index} clearance={gap:.5f} rising={raised}")
                u.log(f"EMBODY_DRAPE_SAMPLE i={index} fall={fall:.4f} span={span:.4f} bend={bend:.4f}")
            if "-checkexplorerseams" in args and (
                    "-checkexplorerboots" in args or index%6==0 or 50<=index<=80 or 154<=index<=224):
                cmd(f"ExplorerSeamSurvey {index}")
            cmd("Shot")
        last = now
        index += 1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
