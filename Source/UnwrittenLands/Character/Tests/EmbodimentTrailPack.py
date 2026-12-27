"""Offscreen test of local presentation on the ordinary Windward outfit.
No catalogue, persisted identity, inventory, profile edits or manual UI here.
"""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args=set(u.SystemLibrary.get_command_line().lower().split())
substep="-packsubstep" in args
fps=120 if substep else 60
assert {"-waymarktest","-renderoffscreen","-unattended","-benchmark",f"-fps={fps}"}<=args
assert not args.intersection({"-embodiment","-explorerpack","-classicwalker","-explorercourse"})
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
frame=0
done=False
last=None
deadline=time.monotonic()+125.
captures=[]
hem_steps=[]
last_hem=None
turn="-packturn" in args
turn_sign=-1. if "-reversepackturn" in args else 1.
yaw_samples={}
changes={}
zero_steps=[]


def finish(result):
    global done,deadline
    u.log(f"EMBODY_TRAILPACK {result} frame={frame} captures={captures}")
    done=True
    deadline=time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def between_solves(world,p,pc,dress,gear):
    # Exercise the ordinary 90 Hz sheet on a faster display. Stagger
    # mount times across all four phases of the 120 Hz clock.
    if frame in (6,8,20,210,216,218):
        key="W" if frame in (20,210) else "C"
        edge="+" if frame in (6,20,216) else "-"
        u.SystemLibrary.execute_console_command(world,"Input."+edge+"key "+key,pc)
    if frame==20:
        yaw_samples["start"]=pc.get_control_rotation().yaw
    if 20<=frame<=205:
        pc.set_control_rotation(u.Rotator(yaw=yaw_samples["start"]+turn_sign*(frame-20)*1.15,pitch=-12.))
        yaw_samples[frame]=p.get_actor_rotation().yaw
    if frame-1 in changes:
        equip,count=changes[frame-1]
        assert dress.has_pack_contact()==equip and bool(gear.pack)==equip
        delta=dress.cloth_steps-count
        yaw=math.remainder(yaw_samples[frame]-yaw_samples[frame-5],360.)
        assert p.capsule_component.get_scaled_capsule_half_height()<base-5.
        assert math.isfinite(dress.hem.length()) and delta in (0,1)
        if equip and not delta and yaw*turn_sign>1.:
            assert gear.pack.is_visible() and not gear.pack.get_editor_property("owner_no_see")
            assert dress.cloak.is_visible()
            zero_steps.append(frame)
            if "-explorershots" in args:
                u.SystemLibrary.execute_console_command(world,"Shot",pc)
                captures.append(frame)
        u.log(f"EMBODY_PACK_DISPLAY f={frame} equip={equip} steps={delta} yaw5={yaw} hem={dress.hem}")
    # 17 frames between successive loads prevents phase locking.
    if 60<=frame<196 and (frame-60)%17 in (0,9):
        equip=(frame-60)%17==0
        changes[frame]=(equip,dress.cloth_steps)
        assert gear.set_trail_pack(equip)
    if frame==252:
        assert len(changes)==16 and zero_steps and not gear.pack and not dress.has_pack_contact()
        assert p.capsule_component.get_scaled_capsule_half_height()==base
        u.log(f"EMBODY_PACK_DISPLAY zero_step_loads={zero_steps}")
        finish("PASS substep")


def tick(_):
    global done,last,frame,walker,pieces,canvas,component,steps,base,origin,last_hem
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            return finish("DEFER player")
        assert time.monotonic()<deadline
        world=editor.get_game_world()
        if not world:
            return
        now=u.GameplayStatics.get_time_seconds(world)
        if now<2. or now==last:
            return
        p=u.GameplayStatics.get_player_character(world,0)
        if not p:
            return
        pc=p.get_controller()
        gear=p.get_component_by_class(u.ExplorerGear)
        dress=p.get_component_by_class(u.ExplorerWardrobe)
        act=p.get_component_by_class(u.ExplorerHands)
        pose=p.get_component_by_class(u.ExplorerExpression)
        if last is None:
            if not all((gear,dress,act,pose,pc,dress and dress.cloak)) or not pose.can_express():
                return
            assert not gear.pack and not dress.has_pack_contact()
            walker=p
            pieces=(dress.portrait,dress.tunic,dress.boots,dress.cloak)
            assert all(pieces)
            base=p.capsule_component.get_scaled_capsule_half_height()
            origin=p.get_actor_location()
            steps=dress.cloth_steps
        else:
            assert abs(now-last-1./fps)<.0005
        last=now
        assert p==walker
        assert pieces==(dress.portrait,dress.tunic,dress.boots,dress.cloak)
        if substep:
            between_solves(world,p,pc,dress,gear)
            frame+=1
            return
        height=p.capsule_component.get_scaled_capsule_half_height()
        if not turn or frame<=590 or frame>=748:
            assert height==base
        if turn and frame>=590:
            # Continue on the same walker, using the ordinary stance and
            # movement bindings. Require real pawn rotation at both changes.
            if frame in (590,592,620,705,715,717):
                key="C" if frame in (590,592,715,717) else "W"
                edge="+" if frame in (590,620,715) else "-"
                u.SystemLibrary.execute_console_command(world,"Input."+edge+"key "+key,pc)
            if frame==620:
                yaw_samples["start"]=pc.get_control_rotation().yaw
            if 620<=frame<=700:
                facing=turn_sign*(frame-620)*1.65+yaw_samples["start"]
                pc.set_control_rotation(u.Rotator(yaw=facing,pitch=-12.))
                yaw_samples[frame]=p.get_actor_rotation().yaw
                assert height<base-5.
                if frame in (648,682):
                    change=(yaw_samples[frame]-yaw_samples[frame-6]+180.)%360.-180.
                    assert change*turn_sign>2.,(frame,change)
                u.log(f"EMBODY_PACK_TURN f={frame} facing={yaw_samples[frame]} height={height} hem={dress.hem}")
            if frame in (691,724):
                pc.toggle_view()
            if frame==710:
                assert pc.local_walk_state().first_person and not gear.pack
            if frame==760:
                assert not pc.local_walk_state().first_person and not dress.has_pack_contact()
        if 501<=frame<=516:
            if last_hem is not None:
                hem_steps.append((dress.hem-last_hem).length())
            last_hem=dress.hem.copy()
        if frame in (15,77,176,312,352,442,507,543) or (turn and frame in (648,682)):
            equip=frame in (15,176,352,507,648)
            weather=gear.fabric_wetness,dress.hem_wetness,dress.shoulder_wetness
            begin=time.perf_counter()
            assert gear.set_trail_pack(equip)
            duration_ms=1000.*(time.perf_counter()-begin)
            component=gear.pack
            assert gear.set_trail_pack(equip) and component==gear.pack
            assert dress.has_pack_contact()==equip
            assert (gear.fabric_wetness,dress.hem_wetness,dress.shoulder_wetness)==weather
            if equip:
                canvas=gear.pack.get_material(0)
                assert isinstance(canvas,u.MaterialInstanceDynamic)
                assert canvas.get_editor_property("parent").get_name()=="M_TrailCanvas"
                assert str(component.get_attach_socket_name())=="spine_03"
                assert component.get_editor_property("cast_hidden_shadow")
                assert component.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
                assert component.get_editor_property("static_mesh").get_name()=="SM_TrailPack"
                assert component.get_editor_property("owner_no_see")==p.mesh.get_editor_property("owner_no_see")
            else:
                assert not gear.pack
            u.log(f"EMBODY_PACK_CHANGE f={frame} on={equip} seated={pose.seated_amount()} moisture={weather} wall_ms={duration_ms:.4f}")
        if frame==92:
            assert act.request_sit()
        if frame==206:
            assert pose.seated_amount()>.99
            assert act.request_stand(pose.expression.ticket)
        if frame in (262,378):
            pc.toggle_view()
        if frame in (300,356,413):
            assert pc.local_walk_state().first_person==(frame<378)
            assert gear.pack.get_editor_property("owner_no_see")==pc.local_walk_state().first_person
        if frame in (410,518):
            u.SystemLibrary.execute_console_command(world,"Input."+("+" if frame==410 else "-")+"key W",pc)
        if frame in (13,62,89,167,198,251,301,358,408,441,476,506,507,508,509,510,517,578) or (turn and frame in (635,647,648,649,657,681,682,683,710,750)):
            parts=[item for item in p.get_components_by_class(u.StaticMeshComponent)
                   if item.get_editor_property("static_mesh") and
                   item.get_editor_property("static_mesh").get_name()=="SM_TrailPack"]
            assert len(parts)==int(bool(gear.pack))==int(dress.has_pack_contact())
            if gear.pack:
                assert gear.pack==component and canvas==gear.pack.get_material(0)
                assert abs(canvas.get_scalar_parameter_value("FabricWetness")-gear.fabric_wetness)<.001
                offset=(component.get_world_location()-p.mesh.get_socket_location("spine_03")).length()
                assert math.isfinite(offset) and 5.<offset<68.
            if "-explorershots" in args:
                u.SystemLibrary.execute_console_command(world,"Shot",pc)
                captures.append(frame)
        if frame==590:
            assert (p.get_actor_location()-origin).length()>220.
            assert dress.cloth_steps>steps and not gear.pack and not dress.has_pack_contact()
            assert len(hem_steps)==15 and all(math.isfinite(x) for x in hem_steps)
            u.log(f"EMBODY_PACK_RUN hem_steps_cm={hem_steps}")
        if frame==(760 if turn else 590):
            # The standalone fixture owns this specific actor. End play
            # with the item mounted and check the component survives no longer.
            assert gear.set_trail_pack(True) and dress.has_pack_contact()
            old=gear.pack
            gear.destroy_component(p)
            assert not dress.has_pack_contact()
            assert old not in p.get_components_by_class(u.StaticMeshComponent)
            return finish("PASS")
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
