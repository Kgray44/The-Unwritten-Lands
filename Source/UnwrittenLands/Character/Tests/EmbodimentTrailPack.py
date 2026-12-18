"""Offscreen test of local presentation on the ordinary Windward outfit.
No catalogue, persisted identity, inventory, profile edits or manual UI here.
"""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args=set(u.SystemLibrary.get_command_line().lower().split())
assert {"-waymarktest","-renderoffscreen","-unattended","-benchmark","-fps=60"}<=args
assert not args.intersection({"-embodiment","-explorerpack","-classicwalker","-explorercourse"})
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
frame=0
done=False
last=None
deadline=time.monotonic()+125.
captures=[]


def finish(result):
    global done,deadline
    u.log(f"EMBODY_TRAILPACK {result} frame={frame} captures={captures}")
    done=True
    deadline=time.monotonic()+8
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(_):
    global done,last,frame,walker,pieces,canvas,component,steps,base,origin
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
            assert abs(now-last-1./60.)<.0005
        last=now
        assert p==walker and p.capsule_component.get_scaled_capsule_half_height()==base
        assert pieces==(dress.portrait,dress.tunic,dress.boots,dress.cloak)
        if frame in (15,77,176,312,352,442,507,543):
            equip=frame in (15,176,352,507)
            weather=gear.fabric_wetness,dress.hem_wetness,dress.shoulder_wetness
            assert gear.set_trail_pack(equip)
            component=gear.pack
            assert gear.set_trail_pack(equip) and component==gear.pack
            assert dress.has_pack_contact()==equip
            assert (gear.fabric_wetness,dress.hem_wetness,dress.shoulder_wetness)==weather
            if equip:
                canvas=gear.pack.get_material(0)
                assert isinstance(canvas,u.MaterialInstanceDynamic)
                assert canvas.get_editor_property("parent").get_name()=="M_TrailCanvas"
                assert str(component.get_attach_socket_name())=="spine_03"
                assert component.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION
                assert component.get_editor_property("static_mesh").get_name()=="SM_TrailPack"
                assert component.get_editor_property("owner_no_see")==p.mesh.get_editor_property("owner_no_see")
            else:
                assert not gear.pack
            u.log(f"EMBODY_PACK_CHANGE f={frame} on={equip} seated={pose.seated_amount()} moisture={weather}")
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
        if frame in (13,62,89,167,198,251,301,358,408,441,476,517,578):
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
            return finish("PASS")
        frame+=1
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle=u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
