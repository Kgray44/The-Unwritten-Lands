"""Matched first-person trial in fitted Windward. No saved settings or pawn edits."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = set(u.SystemLibrary.get_command_line().split())
assert {"-FreeGaze", "-GazeProbe", "-GazeSteps", "-WaymarkTest", "-unattended",
        "-Deterministic", "-benchmark", "-fps=60"} <= args
assert not args & {"-ExplorerCourse", "-Embodiment", "-WayfinderReview", "-StockCamera"}
choices={"-GazeStill":"steady","-GazeFull":"full","-GazeTrail":"trail","-GazeRigid":"rigid"}
modes=[v for k,v in choices.items() if k in args]
assert len(modes)<=1
mode=modes[0] if modes else "natural"
third=mode in ("trail","rigid")
inspect = "-GazeInspect" in args
assert not inspect or mode=="full"
quiet="-GazeNoSway" in args
assert not quiet or mode=="natural"
film = "-GazeFilm" in args
check_stop = "-GazeCheckStop" in args
assert not check_stop or (mode=="full" and not inspect)
crown = "-GazeCrown" in args
assert not crown or (third and not film)
vertical = "-GazeHeight" in args
assert not vertical or crown
branch = None
gates="-GazeGates" in args
assert not gates or ({"-GazeSightline","-GazeFirTest"}<=args and not crown and not film)
if "-GazeNeedles" in args or "-GazeFirTest" in args:
    import runpy
    from pathlib import Path
    assert mode=="trail" and not vertical
    script="Sightline.py" if "-GazeFirTest" in args else "GazeBranchTrial.py"
    helper=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))/"Tests/FreeGaze"/script
    try:
        branch=runpy.run_path(str(helper))["prepare"](args)
    except Exception:
        u.SystemLibrary.quit_editor()
        raise
distances = (325,270,225,190,150,325)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
done, walker = False, None
frame = -32
last_time = None
deadline = time.monotonic()+210
shots = 0


def finish(state):
    global done, deadline
    done = True
    if branch:
        branch.restore()
    u.log(f"GAZE_STEPS {state} mode={mode} frames={frame} shots={shots}")
    deadline = time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def ease(t):
    t = max(0., min(1., t))
    return t*t*(3.-2.*t)


def tree_transforms(world, origin):
    # Diagnostic only. Record actual exposed instance transforms once.
    island=gs.get_actor_of_class(world,u.Island)
    count=0
    for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
        mesh=batch.get_editor_property("static_mesh")
        if not mesh or mesh.get_name() not in ("SM_Fir","SM_FirRange","SM_FirNanite"):
            continue
        for i in batch.get_instances_overlapping_sphere(origin,850.,True):
            t=batch.get_instance_transform(i,True)
            p=t.translation-origin
            if p.length()>850.:
                continue
            q=t.rotation
            s=t.scale3d
            count+=1
            u.log(f"GAZE_FIR {mesh.get_name()} {i} "+" ".join(f"{v:.7f}" for v in (
                p.x,p.y,p.z,q.x,q.y,q.z,q.w,s.x,s.y,s.z)))
    assert count>0


def tick(dt):
    global frame, walker, shots, turn_start, last_time
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic() < deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<1.:
            return
        # Slate can tick more than once while the world is paused for
        # streaming. Do not advance inputs or capture duplicate poses.
        now = gs.get_time_seconds(world)
        if now==last_time:
            return
        if last_time is not None:
            assert abs(now-last_time-1./60.)<.0002
        last_time = now
        pawn = gs.get_player_character(world,0)
        if not walker:
            if not pawn or not pawn.character_movement.is_moving_on_ground():
                return
            walker = pawn
        pc = pawn.get_controller()
        cam = gs.get_player_camera_manager(world,0)
        assert pawn==walker and pc and pc.get_view_target()==pawn
        def cmd(message):
            u.SystemLibrary.execute_console_command(world,message,pc)
        if frame==-32:
            cmd("FreeGaze.Check "+mode)
            pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-6.))
            pc.get_hud().set_editor_property("show_hud",False)
            if not third:
                pc.toggle_view()
        if branch:
            branch.update(world,pawn,frame)
        if gates and frame>=720:
            if branch.gates(world,pawn,frame-720):
                finish("PASS")
            else:
                frame+=1
            return
        if crown and frame>=720:
            leg,j=divmod(frame-720,90)
            if leg==len(distances):
                assert shots==54+len(distances)*9
                finish("PASS")
                return
            distance=distances[leg]
            if frame==720:
                tree_transforms(world,pawn.get_actor_location())
            if j==0:
                if vertical:
                    # Test a vertical offset on this disposable PIE modifier.
                    # Keep the original arm and both horizontal axes intact.
                    rig=cam.find_camera_modifier_by_class(u.FreeGazeCamera)
                    assert rig
                    offset=38.+(distance-325)*math.sin(math.radians(75.))
                    rig.set_editor_property("pivot_height_cm",offset)
                    assert abs(rig.get_editor_property("pivot_height_cm")-offset)<.001
                    u.log(f"GAZE_CROWN_VERTICAL leg={leg} shift={offset-38.:.4f}")
                cmd("FreeGaze.Check crown"+str(325 if vertical else distance))
                pc.set_control_rotation(u.Rotator(yaw=turn_start,pitch=-75.))
            if 55<=j<=80:
                pc.set_control_rotation(u.Rotator(yaw=turn_start-90.*ease((j-55)/25.),pitch=-75.))
            if 56<=j<=80 and (j-56)%3==0:
                eye=cam.get_camera_location()-pawn.get_actor_location()
                aim=cam.get_camera_rotation()
                assert abs(aim.pitch+75.)<.01 and abs(aim.roll)<.01
                assert abs(cam.get_fov_angle()-90.)<.01 and pawn.get_velocity().length()<.01
                u.log(f"GAZE_CROWN {leg} {j} {distance} {aim.yaw:.4f} "
                      f"{eye.x:.4f} {eye.y:.4f} {eye.z:.4f}")
                cmd("Shot")
                shots+=1
            frame+=1
            return
        if frame==720:
            assert shots==(600 if film else 0)
            finish("PASS")
            return
        if frame>=0:
            pos = pawn.get_actor_location()
            delta = cam.get_camera_location()-pos
            aim = cam.get_camera_rotation()
            speed = pawn.get_velocity()
            gear = pawn.get_component_by_class(u.ExplorerGear)
            assert gear and pc.local_walk_state().first_person != third
            if not third:
                assert gear.near_body and pawn.mesh.get_editor_property("owner_no_see")
            ctrl=pc.get_control_rotation()
            pitch=(ctrl.pitch+180.)%360.-180.
            yaw=(ctrl.yaw+180.)%360.-180.
            assert abs((aim.yaw-yaw+180.)%360.-180.)<.01
            assert abs(aim.pitch-pitch)<(2.41 if mode in ("natural","full") else .01)
            u.log(f"GAZE_CONTROL {frame} {pitch:.5f} {yaw:.5f}")
            assert abs(aim.roll)<.01
            if check_stop and 340<=frame<=535:
                # The sprint, jump and stop run along +X. A perpendicular
                # wall just touching the front of the standing capsule is
                # the tightest flat stop. Compare actual near-plane corners
                # to that plane without adding a blocker to the video.
                assert abs(yaw)<.001 and abs(speed.y)<.001 and speed.x>=0.
                radius=pawn.capsule_component.get_scaled_capsule_radius()
                width,height=pc.get_viewport_size()
                assert radius>0. and width>0 and height>0
                edges=[pc.deproject_screen_position_to_world(x,y)[0].x-pos.x
                       for x in (0.,float(width-1)) for y in (0.,float(height-1))]
                assert min(edges)>delta.x
                u.log(f"GAZE_STOP sample={frame} radius={radius:.4f} "
                      f"eye={delta.x:.5f} edge={max(edges):.5f}")
                assert max(edges)<radius,(frame,delta,edges,radius)
            if quiet:
                assert abs(aim.pitch-pitch)<.001
                if 535<=frame<=625:
                    # No sideways leakage from body-forward push during
                    # the ninety-degree sidestep or when coming to rest.
                    assert abs(yaw)<.001 and abs(delta.y)<.002,(frame,yaw,delta)
                    if frame in (535,579,610,625):
                        u.log(f"GAZE_SIDE_ZERO frame={frame} lateral={delta.y:.5f} pitch={aim.pitch-pitch:.5f}")
            if inspect and 420<=frame<575:
                assert 44.99<=cam.get_fov_angle()<=90.01
                if 470<=frame<=484:
                    assert cam.get_fov_angle()<45.1 and abs(aim.pitch-pitch)<.61, (
                        frame,cam.get_fov_angle(),aim.pitch-pitch)
            else:
                assert abs(cam.get_fov_angle()-90.)<.01
            if mode=="trail" and frame in (644,650,656):
                cmd("FreeGaze.Check trailAhead")
            assert math.isfinite(delta.length())
            bones = [pawn.mesh.get_socket_location(name).z-pos.z
                     for name in ("pelvis","foot_l","foot_r")]
            u.log(f"GAZE_STEP {frame} "+ " ".join(f"{v:.5f}" for v in (
                pos.x,pos.y,pos.z,speed.x,speed.y,speed.z,
                float(pawn.character_movement.is_moving_on_ground()),
                aim.pitch,aim.yaw,aim.roll,cam.get_fov_angle(),delta.x,delta.y,delta.z,
                pawn.get_actor_rotation().yaw,gs.get_time_seconds(world),*bones)))
            if (film and 120<=frame<720) or (crown and 666<=frame<720):
                cmd("Shot")
                shots+=1
            # Begin at rest. Look down at the boots, lift to the horizon,
            # sprint, land, brake, sidestep, then turn using real input routing.
            if frame in (160,340,400,405,414,484,486,535,610,636,662):
                key = {160:"+W",340:"+LeftShift",400:"+SpaceBar",405:"+SpaceBar 0",
                       414:"-SpaceBar",484:"-W",486:"-LeftShift",535:"+D",610:"-D",
                       636:"+MouseX 5",662:"-MouseX"}[frame]
                cmd("Input."+key[0]+"key "+key[1:])
            # Removing a forced key flushes all pressed keys in the editor.
            # Inspect throughout landing and release with the movement key.
            if inspect and frame in (420,484):
                cmd("Input."+("+" if frame==420 else "-")+"key RightMouseButton")
            if frame==670:
                turn_start=aim.yaw
            if 670<=frame<=715:
                # A second turn over the shoulder line at boot pitch.
                pc.set_control_rotation(u.Rotator(yaw=turn_start-90.*ease((frame-688)/26.),
                    pitch=-6.-69.*ease((frame-670)/17.)))
            if 221<=frame<=336:
                down = ease((frame-221)/38.)-ease((frame-298)/38.)
                pc.set_control_rotation(u.Rotator(yaw=0.,pitch=-6.-69.*down))
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
