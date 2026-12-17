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
weather_review = stone_review and "-StoneWeather" in options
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

def stone_positions(island, rocks):
    if "-MatchedStones" in options:
        # Repeat 031 even when plant counts or tile priority change.
        positions=[rocks.get_instance_transform(i,True).translation
                   for i in range(rocks.get_instance_count())]
        return [next(p for p in positions if math.hypot(p.x-x,p.y-y)<.1)
                for x,y in ((-974.26,1765.50),(-2975.50,366.69))]
    # Walking from spawn to the nearest rock puts the lens inside a fir.
    # Rank stones by nearby grass patches and room for a reverse angle.
    trees, grass = [], []
    for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
        mesh = batch.get_editor_property("static_mesh")
        if mesh not in (island.get_editor_property("grass"),island.get_editor_property("spruce")):
            continue
        pool = grass if mesh==island.get_editor_property("grass") else trees
        for i in range(batch.get_instance_count()):
            q=batch.get_instance_transform(i,True).translation
            if q.x*q.x+q.y*q.y < 5300**2:
                pool.append((q.x,q.y))
    ranked=[]
    for i in range(rocks.get_instance_count()):
        tr=rocks.get_instance_transform(i,True)
        q=tr.translation
        if q.x*q.x+q.y*q.y>4200**2 or q.z<230. or tr.scale3d.x<.7:
            continue
        gap=min(((x-q.x)**2+(y-q.y)**2 for x,y in trees),default=5300**2)**.5
        cover=sum((x-q.x)**2+(y-q.y)**2<430**2 for x,y in grass)
        ranked.append((min(780.,gap)*.08+cover+12.*tr.scale3d.x,i,q))
    assert len(ranked)>=2
    return [q for _,_,q in sorted(ranked,reverse=True)[:2]]


def check_margin(island,rocks,centre):
    # Trace the collision surface at blade height, along each root's
    # horizontal bearing. Ignore misses on the buried side of a slope.
    distances=[]
    for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
        if batch.get_editor_property("static_mesh")!=island.get_editor_property("grass"):
            continue
        for i in range(batch.get_instance_count()):
            tr=batch.get_instance_transform(i,True)
            p=tr.translation
            if math.hypot(p.x-centre.x,p.y-centre.y)>360.:
                continue
            origin=p+u.Vector(0.,0.,12.)
            hit=rocks.line_trace_component(origin,u.Vector(centre.x,centre.y,origin.z),False,False,False)
            if hit:
                distances.append((round((hit[0]-origin).length(),1),round(tr.scale3d.x,2),
                                  round(tr.scale3d.z,2),round(p.x-centre.x),round(p.y-centre.y)))
    assert distances
    u.log(f"GENESIS_STONE_MARGIN roots={len(distances)} within50={sum(d[0]<=50 for d in distances)} closest={sorted(distances)[:6]}")


def tick(dt):
    global start, stage, yaw, origin, stones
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
            if stone_review and now<2.:
                return
            island = gs.get_actor_of_class(w,u.Island)
            meshes = ("SM_BoulderFit",) if stone_review else ("SM_Fir","SM_FirRange","SM_FirNanite","SM_Spruce")
            batch = next(b for b in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
                         if b.get_editor_property("static_mesh").get_name() in meshes
                         and (not stone_review or b.get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION))
            if "-OpenNeedles" in options:
                assert "-NeedleTrial" in options
                material = batch.get_material(0)
                assert isinstance(material, u.MaterialInstanceDynamic)
                material.set_scalar_parameter_value("NeedleDensity", .38)
                material.set_scalar_parameter_value("NeedleTransmission", .45)
                assert abs(material.get_scalar_parameter_value("NeedleDensity")-.38)<.001
                u.log("GENESIS_NEEDLES density=.38 transmission=.45")
            origin = p
            if stone_review:
                stones=stone_positions(island,batch)
                if weather_review:
                    assert shots and "-FaceControls" in options
                    island.set_editor_property("transition_seconds",1.)
                    assert island.select_face(0)
            nearest = min((batch.get_instance_transform(i,True).translation-p
                           for i in range(batch.get_instance_count())), key=lambda v:v.length())
            yaw = math.degrees(math.atan2(nearest.y,nearest.x))
            start = now
            u.log(f"GENESIS_VIEWPOINT yaw={yaw:.2f} distance_cm={nearest.length():.1f}")
        t = now-start
        if stone_review:
            events = ((0.,"front"),(.5,"Input.+key V"),(.6,"Input.-key V"),(2.4,"Shot"),
                      (3.2,"reverse"),(5.4,"Shot"),(6.1,"second"),(8.6,"Shot"),(9.7,"Shot"))
            if weather_review:
                events += ((10.,"tempest"),(14.,"Shot"),(14.8,"Shot"),(15.3,"reverse"),
                           (17.5,"Shot"),(18.2,"front"),(20.6,"Shot"),(21.4,"Shot"))
            if stage<len(events) and t>=events[stage][0]:
                cmd = events[stage][1]
                if cmd=="tempest":
                    assert gs.get_actor_of_class(w,u.Island).select_face(3)
                elif cmd in ("front","reverse","second"):
                    q=stones[int(cmd=="second")]
                    dx=320. if cmd=="reverse" else -320.
                    island=gs.get_actor_of_class(w,u.Island)
                    target=q+u.Vector(dx,75.,0.)
                    z=island.sample_environment(target).floor_z
                    pawn.set_actor_location(u.Vector(target.x,target.y,z+117.),False,True)
                    yaw=math.degrees(math.atan2(-75.,-dx))
                    pitch=math.degrees(math.atan2(q.z+45.-z-155.,math.hypot(dx,75.)))
                    pc.set_control_rotation(u.Rotator(roll=0.,pitch=pitch,yaw=yaw))
                    u.log(f"GENESIS_STONE_VIEW {cmd} stone={q}")
                elif cmd!="Shot" or shots:
                    if weather_review and cmd=="Shot":
                        island=gs.get_actor_of_class(w,u.Island)
                        if stage==3:
                            rocks=next(b for b in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
                                       if b.get_editor_property("static_mesh").get_name()=="SM_BoulderFit"
                                       and b.get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION)
                            for stone in stones:
                                check_margin(island,rocks,stone)
                        title=island.climate_at(now).get_editor_property("title")
                        assert title==("Ocean Tempest" if t>10. else "Morning Stillness")
                        u.log(f"GENESIS_STONE_SKY {title} wind={island.wind_at(now).length():.3f}")
                    send(cmd)
                stage+=1
            if t>events[-1][0]+.9:
                assert stage==len(events) and pawn.character_movement.is_moving_on_ground()
                u.log("GENESIS_STONE_VIEW PASS two rocks, three angles")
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
