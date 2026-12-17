"""Two local PIE worlds. Launch only in a dedicated unattended editor with -CompanionTest."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

assert "-CompanionTest" in u.SystemLibrary.get_command_line()
pair_trace="-PairTrace" in u.SystemLibrary.get_command_line().split()
trace_end=None
if pair_trace:
    assert all(arg in u.SystemLibrary.get_command_line().split()
               for arg in ("-unattended","-SettlePair","-PairAudit"))
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
if "-FieldGrassControl" in u.SystemLibrary.get_command_line():
    assert "-unattended" in u.SystemLibrary.get_command_line() and not player_launched()
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    control=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    assert control.get_editor_property("grass_override").get_name()=="M_StoneGrass"
    previous=u.load_asset("/Game/UnwrittenLands/Environment/M_FieldGrass")
    assert previous
    control.set_editor_property("grass_override",previous)
    u.log("GENESIS_PAIR_CONTROL grass="+previous.get_name())
if "-GlintControl" in u.SystemLibrary.get_command_line():
    assert "-unattended" in u.SystemLibrary.get_command_line() and not player_launched()
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    control=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    assert control.get_editor_property("creek_material").get_name() in ("M_CreekStorm","M_CreekDrift","M_CreekFacets")
    original=u.load_asset("/Game/UnwrittenLands/Environment/M_CreekGlints")
    assert original
    control.set_editor_property("creek_material",original)
    u.log("GENESIS_PAIR_CONTROL creek="+original.get_name())
requested = time.monotonic()
deadline = requested + 42
done = False
stage = 0
after = 0.
last = ""
paired_sun = "-PairedSun" in u.SystemLibrary.get_command_line()
paired_wind = "-PairedWind" in u.SystemLibrary.get_command_line()
paired_face = "-PairedFace" in u.SystemLibrary.get_command_line()
wind_dial = "-WindDial" in u.SystemLibrary.get_command_line()
rain_dial = "-RainDial" in u.SystemLibrary.get_command_line()
assert not rain_dial or not (paired_face or paired_sun or paired_wind)
paired_moon = "-PairedMoon" in u.SystemLibrary.get_command_line()
gust_display = "-GustDisplay" in u.SystemLibrary.get_command_line()
moon_clouds = "-MoonClouds" in u.SystemLibrary.get_command_line()
assert not moon_clouds or paired_moon
assert not paired_moon or (paired_face and not wind_dial)
weather_key = "Five" if paired_moon else "Four"
assert not wind_dial or paired_face
assert not paired_face or (not paired_sun and not paired_wind and "-FaceControls" in u.SystemLibrary.get_command_line())
override_front = "-WindOverrides" in u.SystemLibrary.get_command_line()
assert not override_front or paired_wind
pair_audit = "-PairAudit" in u.SystemLibrary.get_command_line()
shadow_pulse = "-CloudShadowPulse" in u.SystemLibrary.get_command_line()
grass_pulse = "-MeadowPulse" in u.SystemLibrary.get_command_line()
steady_grass = "-SteadyMeadow" in u.SystemLibrary.get_command_line()
reverse_grass = "-ReverseMeadow" in u.SystemLibrary.get_command_line()
assert not reverse_grass or steady_grass
assert not steady_grass or grass_pulse
grass_start = None
grass_phase = 0
grass_batches = []
if grass_pulse:
    assert pair_audit and wind_dial and not shadow_pulse
    assert "-unattended" in u.SystemLibrary.get_command_line()
if shadow_pulse:
    assert pair_audit and paired_face and "-unattended" in u.SystemLibrary.get_command_line()
shadow_var = "r.VolumetricCloud.ShadowMap"
shadow_start = None
shadow_step = 0
balanced = "-PairBalanced" in u.SystemLibrary.get_command_line()
quality_keys = ["+key G","-key G","+key G","-key G"] if balanced else []
creek_lenses = "-CreekLensPair" in u.SystemLibrary.get_command_line()
lens_targets = []

def place_creek_lenses(worlds,now):
    # Run after the ordinary paired movement capture. Keep both characters
    # in place and move only their local cameras along the actual course.
    island=gs.get_actor_of_class(worlds[0],u.Island)
    candidates=[p+u.Vector(0.,0.,175.) for p in island.trace_creek_course() if p.z>130.]
    assert len(candidates)>10
    eyes=sorted(candidates,key=lambda p:island.rain_at(p,now+.75))
    lens_targets[:]=[eyes[0],eyes[-1]]
    for world,eye in zip(worlds,lens_targets):
        pawn=gs.get_player_character(world,0)
        lens=pawn.get_component_by_class(u.CameraComponent)
        lens.set_absolute(True,True,False)
        lens.set_world_location_and_rotation(eye,u.Rotator(roll=0.,pitch=-70.,yaw=0.),False,True)

def check_creek_lenses(worlds):
    readings=[]
    outflows=[]
    for label,world,target in zip(("host","peer"),worlds,lens_targets):
        island=gs.get_actor_of_class(world,u.Island)
        eye=gs.get_player_camera_manager(world,0).get_camera_location()
        assert (eye-target).length()<1.,(label,eye,target)
        surface=island.get_editor_property("creek_material")
        expected="M_CreekFacets" if "-FacetSaved" in u.SystemLibrary.get_command_line() else "M_CreekDrift"
        if "-OutletSaved" in u.SystemLibrary.get_command_line():
            expected="M_RiverOutlet"
        assert surface.get_name()==expected
        film,=[c.get_material(0) for c in island.get_components_by_class(u.ProceduralMeshComponent)
               if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
               and c.get_material(0).get_editor_property("parent")==surface]
        stamp=gs.get_game_state(world).get_server_world_time_seconds()
        # 10 Hz climate ticks may precede the capture by a frame or more.
        rain=[island.rain_at(eye,stamp-i*.02) for i in range(9)]
        read=film.get_scalar_parameter_value
        local=read("RainIntensity")
        if expected=="M_RiverOutlet":
            ocean=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                       if c.get_name()=="Tide").get_material(0)
            amount=read("Runoff")
            rate=film.get_vector_parameter_value("RiverJet").b
            assert abs(amount-island.ground_wetness(stamp))<.015
            assert abs(rate-ocean.get_vector_parameter_value("RiverJet").b)<.00001
            join=ocean.get_scalar_parameter_value("OutletFoamJoin")
            rise=ocean.get_vector_parameter_value("RiverMouth").b
            assert 0.<join<=1. and abs(rise-amount)<.00001
            u.log(f"GENESIS_FOAM_LENS view={label} runoff={rise:.4f} join={join:.4f}")
            outflows.append(rate/((1.+.2*amount)*(1.+.125*amount)))
            u.log(f"GENESIS_JET_LENS view={label} wet={amount:.4f} flow={rate:.5f} dry={outflows[-1]:.5f}")
        dry,scatter=read("WaterSpecular"),read("RainScatter")
        assert abs(dry-.21)<.001 and abs(scatter-.42)<.001
        assert min(rain)-.005<=local<=max(rain)+.005,(label,local,rain)
        u.log(f"GENESIS_LENS view={label} time={stamp:.3f} eye={eye} field={rain[0]:.4f} "
              f"material={local:.4f} expected_specular={dry*(1.-scatter*local):.5f}")
        readings.append((film,local))
    assert readings[0][0]!=readings[1][0] and readings[1][1]-readings[0][1]>.04
    if outflows:
        assert len(outflows)==2 and min(outflows)>0. and abs(outflows[0]-outflows[1])<.00001
    u.log("GENESIS_LENS PASS distinct local creek material inputs")

def scene_quality():
    return [u.SystemLibrary.get_console_variable_int_value("sg."+group+"Quality")
            for group in ("Shadow","Effects","Reflection","PostProcess","GlobalIllumination")]

original_quality = scene_quality()

def island_state(world):
    """Sample once at join and again after movement. Keep world IDs out of logs."""
    islands = gs.get_all_actors_of_class(world, u.Island)
    if len(islands) != 1:
        raise RuntimeError(f"Expected one island, found {len(islands)}")
    island = islands[0]
    surface = island.get_components_by_class(u.GenesisTerrain)
    if len(surface) != 1:
        raise RuntimeError(f"Expected one terrain component, found {len(surface)}")
    batches = island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
    # Camera-local grass is expected to differ. Keep the exact comparison
    # for all persistent obstacles, then check overlapping tiles after motion.
    if island.get_editor_property("recipe").get_editor_property("version") in (2,3,4,5,6):
        grass=island.get_editor_property("grass")
        batches=[b for b in batches if b.get_editor_property("static_mesh")!=grass]
    grove = sorted((b.get_editor_property("static_mesh").get_name(), b.get_instance_count())
                   for b in batches)
    if not grove:
        raise RuntimeError("Missing Windward grove")
    waves = ()
    if "-SwellTest" in u.SystemLibrary.get_command_line() and not (paired_wind or paired_face):
        from SwellProbe import check_swell
        waves = check_swell(island, True)
    return (waves, island.get_editor_property("world_id").export_text(),
            island.get_editor_property("recipe").export_text(),
            island.get_editor_property("authored_revision"),
            island.get_editor_property("tree_cover"), surface[0].get_name(), grove)


def check_meadow(host,peer):
    import math
    samples=[]
    for world in (host,peer):
        island=gs.get_actor_of_class(world,u.Island)
        if island.get_editor_property("recipe").get_editor_property("version") not in (2,3,4,5,6):
            return
        tiles={}
        for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
            if batch.get_editor_property("static_mesh")!=island.get_editor_property("grass"):
                continue
            size=batch.get_instance_count()
            assert size>0
            point=batch.get_instance_transform(0,False).translation
            key=math.floor(point.x/1200),math.floor(point.y/1200)
            assert key not in tiles
            tiles[key]=(size,tuple(batch.get_instance_transform(i,False).export_text()
                                   for i in (0,size//2,size-1)))
        samples.append(tiles)
    a,b=samples
    common=a.keys() & b.keys()
    assert common and all(a[k]==b[k] for k in common)
    u.log(f"GENESIS_PAIR_MEADOW host={len(a)} peer={len(b)} shared={len(common)}")


def check_bank_currents(coasts,course):
    # Midpoints alone miss backflow. Sample both margins at the same
    # server time and require the peer to agree on wetness and direction.
    wet=reverse=dry=0
    for a,b in zip(course,course[1:]):
        if b.z<130.:
            continue
        d=b-a
        length=(d.x*d.x+d.y*d.y)**.5
        across=u.Vector(-d.y/length,d.x/length,0.)
        for offset in range(-360,361,20):
            if not offset:
                continue
            p=(a+b)*.5+across*offset
            host,peer=[c.water_at(p,12.25) for c in coasts]
            assert (host.valid,host.is_creek)==(peer.valid,peer.is_creek)
            if not host.is_creek:
                if not host.valid:
                    left,right=[c.sample_environment(p) for c in coasts]
                    assert left.valid and right.valid and abs(left.floor_z-right.floor_z)<.01
                    dry+=1
                continue
            assert abs(host.mean_depth-peer.mean_depth)<.01
            v=host.particle_velocity
            assert (v-peer.particle_velocity).length()<.01
            wet+=1
            reverse+=int(v.x*d.x+v.y*d.y < -5.*length)
    assert wet>100 and reverse>0 and dry>100,(wet,reverse,dry)
    u.log(f"GENESIS_BANK_PAIR PASS wet={wet} reverse={reverse} dry={dry}")


def stop_pair_trace():
    global trace_end
    if trace_end is not None:
        trace_end=None
        editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
        u.SystemLibrary.execute_console_command(editor.get_editor_world(),"Trace.Stop")
        u.log("GENESIS_PAIR_TRACE stop")

def finish():
    global done, deadline
    stop_pair_trace()
    for batch,count in grass_batches:
        if u.SystemLibrary.is_valid(batch):
            batch.set_visibility(True)
    grass_batches.clear()
    if shadow_step==1:
        # A failed or preempted probe may end inside the pulse. The
        # disposable editor must never retain a disabled shadow map.
        editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
        u.SystemLibrary.execute_console_command(editor.get_editor_world(),shadow_var+" 1")
    done = True
    deadline = time.monotonic() + 10
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def tick(dt):
    global trace_end
    global stage, after, start, last, joined, creek_dry
    global shadow_step, shadow_start
    global grass_start, grass_phase
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() > deadline:
            u.unregister_slate_post_tick_callback(handle)
            restored = scene_quality()
            u.log(f"GENESIS_PAIR_RESTORE original={original_quality} restored={restored}")
            if original_quality!=restored or level.is_in_play_in_editor():
                u.log_error("GENESIS_PAIR FAIL quality restoration")
            u.SystemLibrary.quit_editor()
        return
    try:
        if trace_end is not None and time.monotonic()>=trace_end:
            stop_pair_trace()
        if player_launched():
            u.log("GENESIS_PAIR DEFER player launched")
            finish()
            return
        if time.monotonic() > deadline:
            raise RuntimeError("Companion timeout " + last)
        if not level.is_in_play_in_editor():
            return
        worlds = u.EditorLevelLibrary.get_pie_worlds(False)
        host = next((w for w in worlds if gs.get_game_mode(w)), None)
        peer = next((w for w in worlds if not gs.get_game_mode(w)), None)
        if not host or not peer:
            last = f"worlds={len(worlds)}"
            return
        now = gs.get_time_seconds(host)
        if grass_start is not None and grass_phase<4:
            age=now-grass_start
            schedule=(.5,2.5,4.5,6.5) if steady_grass else (3.3,5.3,7.6,9.6)
            if age>=schedule[grass_phase]:
                # Toggle only rendering in this disposable PIE session.
                # Keep the planted instances, colliders and wind update alive.
                current=[]
                for world in (host,peer):
                    island=gs.get_actor_of_class(world,u.Island)
                    if steady_grass:
                        assert abs(island.wind_at(now).length()-17.709)<.01
                    mesh=island.get_editor_property("grass")
                    for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
                        if batch.get_editor_property("static_mesh")==mesh:
                            current.append((batch,batch.get_instance_count()))
                assert current
                if grass_phase==0:
                    assert all(batch.is_visible() for batch,_ in current)
                    grass_batches.extend(current)
                else:
                    assert dict(current)==dict(grass_batches), "meadow streamed during pulse"
                visible=bool(grass_phase%2) != reverse_grass
                for batch,_ in grass_batches:
                    batch.set_visibility(visible)
                    assert batch.is_visible()==visible
                grass_phase+=1
                size=sum(n for _,n in current)
                u.log(f"GENESIS_MEADOW_PULSE age={age:.4f} visible={int(visible)} batches={len(current)} patches={size}")
        if shadow_start is not None and shadow_step<2:
            age=now-shadow_start
            if age>=(.6,1.5)[shadow_step]:
                value=shadow_step
                u.SystemLibrary.execute_console_command(host,f"{shadow_var} {value}")
                assert u.SystemLibrary.get_console_variable_int_value(shadow_var)==value
                shadow_step+=1
                u.log(f"GENESIS_SHADOW_PULSE age={age:.4f} enabled={value}")
        if now < after:
            return
        if steady_grass and grass_start is not None:
            assert grass_phase==4
            u.SystemLibrary.execute_console_command(host,"CsvProfile STOP",gs.get_player_controller(host,0))
            for batch,_ in grass_batches:
                batch.set_visibility(True)
                assert batch.is_visible()
            grass_start=None
            u.log("GENESIS_MEADOW_STEADY PASS wind=17.709 restored")
            if creek_lenses:
                place_creek_lenses((host,peer),now)
                after=now+.75
            else:
                u.log("GENESIS_PAIR PASS local listen server and remote client")
                finish()
            return
        if lens_targets:
            check_creek_lenses((host,peer))
            u.log("GENESIS_PAIR PASS local listen server and remote client")
            finish()
            return
        walkers = [gs.get_all_actors_of_class(w, u.Character) for w in (host,peer)]
        local = gs.get_player_character(host,0)
        remote = gs.get_player_character(peer,0)
        last = f"host={len(walkers[0])} peer={len(walkers[1])} local={bool(local)} remote={bool(remote)}"
        if not local or not remote or any(len(team)!=2 for team in walkers):
            return
        other = next(p for p in walkers[0] if p != local)
        pc = remote.get_controller()
        here, there = remote.get_actor_location(), other.get_actor_location()
        if not pc or not remote.character_movement.is_moving_on_ground():
            return
        def key(k):
            u.SystemLibrary.execute_console_command(peer, "Input."+k, pc)
        if quality_keys:
            key(quality_keys.pop(0))
            after = now + (.3 if quality_keys else 4.)
            return
        if stage == 0:
            if balanced or "-ExpectBalanced" in u.SystemLibrary.get_command_line():
                quality = scene_quality()
                u.log(f"GENESIS_PAIR_BALANCED settings={quality}")
                assert quality==([2]*5 if balanced else [min(q,2) for q in original_quality])
            if (here-there).length() > 10:
                return
            assert (here-local.get_actor_location()).length()>90
            start = here
            joined = island_state(host)
            if island_state(peer) != joined:
                raise RuntimeError("Host and peer island, terrain or grove differ at possession")
            coasts=[gs.get_actor_of_class(w,u.Island) for w in (host,peer)]
            if coasts[0].get_editor_property("recipe").get_editor_property("version") in (3,4,5,6):
                lo,hi=4800.,17200.
                for _ in range(16):
                    mid=(lo+hi)*.5
                    if coasts[0].sample_environment(u.Vector(mid,0,0)).floor_z>0.:
                        lo=mid
                    else:
                        hi=mid
                wet=0
                for i in range(48):
                    left,right=[c.water_at(u.Vector(hi,0,0),i*.25) for c in coasts]
                    assert left.valid==right.valid and abs(left.surface_z-right.surface_z)<.01
                    wet+=int(left.valid)
                assert 0<wet<48
                u.log(f"GENESIS_SWASH_PAIR PASS wet={wet} dry={48-wet}")
                if "-CreekPair" in u.SystemLibrary.get_command_line():
                    a,b=[c.trace_creek_course() for c in coasts]
                    assert len(a)==len(b) and len(a)>10
                    assert all((left-right).length()<.01 for left,right in zip(a,b))
                    creek_dry=coasts[0].water_at((a[0]+a[1])*.5,12.25).mean_depth
                    hits=0
                    for upstream,downstream in zip(a,a[1:]):
                        if downstream.z<130.:
                            continue
                        p=(upstream+downstream)*.5
                        left,right=[c.water_at(p,12.25) for c in coasts]
                        assert left.valid and right.valid and left.is_creek and right.is_creek
                        assert abs(left.surface_z-right.surface_z)<.01
                        assert abs(left.mean_depth-right.mean_depth)<.01
                        assert (left.particle_velocity-right.particle_velocity).length()<.01
                        hits+=1
                    assert hits>=10
                    u.log(f"GENESIS_CREEK_PAIR PASS nodes={len(a)} midpoints={hits}")
                    if "-CreekFlowPair" in u.SystemLibrary.get_command_line():
                        check_bank_currents(coasts,a)
            u.log(f"GENESIS_PAIR joined {last} elapsed_s={time.monotonic()-requested:.3f} "
                  f"terrain={joined[-2]} grove={joined[-1]}")
            if pair_audit and not steady_grass and "-SettlePair" in options:
                if pair_trace:
                    # Diagnostic run only. Keep its timings separate from
                    # the uninstrumented comparison and any owner session.
                    u.SystemLibrary.execute_console_command(host,"Trace.File cpu,frame,task",local.get_controller())
                    trace_end=time.monotonic()+4.
                    u.log("GENESIS_PAIR_TRACE start")
                # Keep the paired bank sweep out of the first measured interval.
                # Do not drop any rows or move the input relative to CSV start.
                stage=-2
                return
        elif stage==-2:
            stage=-1
            return
        if stage in (-1,0):
            if stage==-1:
                u.log("GENESIS_PAIR settled callbacks=2")
                stage=0
            pc.toggle_view()
            if rain_dial:
                u.SystemLibrary.execute_console_command(host,"Input.+key R",local.get_controller())
            if gust_display:
                key("+key J")
                key("-key J")
            if moon_clouds:
                for w in (host,peer):
                    gs.get_actor_of_class(w,u.Island).set_editor_property("moon_cloud_resolution",.75)
            if paired_face:
                authority = gs.get_actor_of_class(host,u.Island)
                authority.set_editor_property("transition_seconds",8.)
                u.SystemLibrary.execute_console_command(host,"Input.+key "+weather_key,local.get_controller())
            if paired_sun:
                u.SystemLibrary.execute_console_command(host,"Input.+key T",local.get_controller())
            if paired_wind:
                if override_front:
                    authority = gs.get_actor_of_class(host,u.Island)
                    for prop, value in (("wind_multiplier",2.35), ("swell_multiplier",1.45),
                                        ("wind_rise_seconds",9.), ("swell_rise_seconds",24.)):
                        authority.set_editor_property(prop,value)
                u.SystemLibrary.execute_console_command(host,"Input.+key Y",local.get_controller())
            key("+key LeftShift")
            key("+key W")
            if pair_audit and not steady_grass:
                if shadow_pulse:
                    assert u.SystemLibrary.get_console_variable_int_value(shadow_var)==1
                    shadow_start=now
                u.SystemLibrary.execute_console_command(host,"CsvProfile START",local.get_controller())
                if grass_pulse:
                    grass_start=now
            after = now + (1.75 if "-HoldSun" in u.SystemLibrary.get_command_line() else 0.)
        elif stage == 1:
            if rain_dial:
                u.SystemLibrary.execute_console_command(host,"Input.-key R",local.get_controller())
            if paired_face:
                u.SystemLibrary.execute_console_command(host,"Input.-key "+weather_key,local.get_controller())
            if paired_sun:
                u.SystemLibrary.execute_console_command(host,"Input.-key T",local.get_controller())
            if paired_wind:
                u.SystemLibrary.execute_console_command(host,"Input.-key Y",local.get_controller())
            after = now + 2.0
        elif stage == 2:
            key("-key W")
            key("-key LeftShift")
            if gust_display:
                assert pc.get_hud().get_editor_property("show_gusts")
                assert not local.get_controller().get_hud().get_editor_property("show_gusts")
                u.log("GENESIS_GUSTS client only")
            if paired_face:
                key("+key One")
                key("-key One")
            if rain_dial:
                key("+key R")
                key("-key R")
            after = now + (10.0 if paired_sun or paired_wind or paired_face else 1.0)
            if rain_dial:
                after=now+2.3
            if wind_dial:
                after = now + 2.8
        elif wind_dial and stage in (3,4):
            # Start an independent calm during the swell ramp, then restore.
            if stage==4:
                for w in (host,peer):
                    coast=gs.get_actor_of_class(w,u.Island)
                    assert coast.wind_at(now).length()<.01
                    assert coast.swell_at(now+1)>coast.swell_at(now)
                    tide=next(c for c in coast.get_components_by_class(u.ProceduralMeshComponent)
                              if c.get_name()=="Tide").get_material(0)
                    vector=tide.get_vector_parameter_value("WindVelocity")
                    assert abs(vector.r)+abs(vector.g)<.01
                u.log("GENESIS_DIAL both views calm while swell continues")
            for action in ("+key Y","-key Y"):
                u.SystemLibrary.execute_console_command(host,"Input."+action,local.get_controller())
            if stage==3:
                key("+key RightBracket")
                key("-key RightBracket")
            after = now + (3.0 if stage==3 else 4.2)
        else:
            if pair_audit and not steady_grass:
                u.SystemLibrary.execute_console_command(host,"CsvProfile STOP",local.get_controller())
                if grass_pulse:
                    assert grass_phase==4
                if shadow_pulse:
                    assert shadow_step==2 and u.SystemLibrary.get_console_variable_int_value(shadow_var)==1
            if island_state(host) != joined or island_state(peer) != joined:
                raise RuntimeError("Island state changed during paired movement")
            check_meadow(host,peer)
            if rain_dial:
                coast=[gs.get_actor_of_class(w,u.Island) for w in (host,peer)]
                for island in coast:
                    assert abs(island.climate_at(now).get_editor_property("rain")-.52)<.001
                    assert island.ground_wetness(now)>.06
                assert abs(coast[0].rain_at(here,now)-coast[1].rain_at(here,now))<.001
                assert abs(coast[0].ground_wetness(now)-coast[1].ground_wetness(now))<.001
                u.log("GENESIS_RAIN_DIAL PASS host shower, client override rejected")
            distance = (there-start).length()
            error = (there-here).length()
            host_eye = gs.get_player_camera_manager(host, 0).get_camera_location()
            peer_eye = gs.get_player_camera_manager(peer, 0).get_camera_location()
            host_gap = (host_eye-local.get_actor_location()).length()
            peer_gap = (peer_eye-here).length()
            u.log(f"GENESIS_PAIR server_cm={distance:.1f} discrepancy_cm={error:.1f} "
                  f"host_gap_cm={host_gap:.1f} peer_gap_cm={peer_gap:.1f}")
            if not (host_gap > 200 and peer_gap < 120):
                raise RuntimeError("Expected third-person host and first-person peer")
            if paired_sun:
                pitches = [gs.get_actor_of_class(w,u.DirectionalLight).get_actor_rotation().pitch
                           for w in (host,peer)]
                u.log(f"GENESIS_SUN_PAIR pitches={pitches}")
                assert all(abs(p + 9.) < .2 for p in pitches)
            assert distance > 350 and error < 15 and other.character_movement.is_moving_on_ground()
            if paired_face:
                rain=[]
                wetness=[]
                lines=[]
                for w in (host,peer):
                    island=gs.get_actor_of_class(w,u.Island)
                    sample=island.climate_at(now)
                    rain.append(island.rain_at(here,now))
                    wetness.append(island.ground_wetness(now))
                    soil=island.get_component_by_class(u.GenesisTerrain).get_material(0)
                    lines.append(soil.get_scalar_parameter_value("RunupCm"))
                    assert abs(soil.get_scalar_parameter_value("GroundWetness")-wetness[-1])<.02
                    if paired_moon:
                        assert rain[-1]==0.
                        assert sample.get_editor_property("title")=="Moonlit Waters"
                        assert abs(island.wind_at(now).length()-2.403)<.01
                        assert .69<island.swell_at(now)<.8
                        assert abs(island.swell_at(now+5.)-.69)<.001
                        light,=island.get_components_by_class(u.DirectionalLightComponent)
                        assert abs(light.get_editor_property("cloud_shadow_map_resolution_scale")-
                                   island.get_editor_property("moon_cloud_resolution"))<.001
                        assert abs(light.get_editor_property("intensity")-island.get_editor_property("moon_lux"))<.001
                        u.log(f"GENESIS_PAIRED_MOON direction={light.get_forward_vector()}")
                    else:
                        assert sample.get_editor_property("title")=="Ocean Tempest"
                        assert .21<rain[-1]<=1.
                        spray,=island.get_components_by_class(u.Spindrift)
                        assert spray.is_mesh_section_visible(1)
                        assert abs(island.wind_at(now).length()-17.709)<.01
                        assert 1.65<island.swell_at(now)<1.88
                        assert abs(island.swell_at(now+5.)-1.88)<.001
                    tide=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                              if c.get_name()=="Tide").get_material(0)
                    stamp=gs.get_game_state(w).get_server_world_time_seconds()
                    gain=tide.get_scalar_parameter_value("SwellGain")
                    assert abs(island.swell_at(stamp)-gain)<.035
                    u.log(f"GENESIS_PAIRED_FACE air={island.wind_at(now).length():.3f} gain={gain:.3f} swell={island.swell_at(now):.3f}")
                assert abs(rain[0]-rain[1])<.001
                assert abs(wetness[0]-wetness[1])<.001
                assert wetness[0]==0. if paired_moon else wetness[0]>.5
                u.log(f"GENESIS_PAIRED_SOIL wetness={wetness}")
                if not paired_moon and "-CreekPair" in u.SystemLibrary.get_command_line():
                    u.log(f"GENESIS_RUNUP_PAIR cm={lines}")
                    # The storm is still rising. Separate 10 Hz actor ticks
                    # can straddle one sample on the same server clock.
                    assert all(65. < line < 80. for line in lines)
                    assert abs(lines[0]-lines[1])<2.
                    streams=[gs.get_actor_of_class(w,u.Island) for w in (host,peer)]
                    route=streams[0].trace_creek_course()
                    location=(route[0]+route[1])*.5
                    a,b=[stream.water_at(location,now) for stream in streams]
                    assert a.is_creek and b.is_creek and abs(a.mean_depth-b.mean_depth)<.01
                    assert (a.particle_velocity-b.particle_velocity).length()<.01
                    assert wetness[0]>.03 and abs(a.mean_depth-creek_dry-3.*wetness[0])<.08
                    u.log(f"GENESIS_RUNOFF_PAIR PASS depth_cm={a.mean_depth:.3f}")
                u.log(f"GENESIS_PAIRED_RAIN sample={rain}")
            if paired_wind:
                islands = [gs.get_actor_of_class(w,u.Island) for w in (host,peer)]
                from SwellProbe import check_swell
                assert check_swell(islands[0]) == check_swell(islands[1])
                states = [(i.wind_at(now).length(),i.swell_at(now),i.swell_at(now+15.)) for i in islands]
                target = 1.45 if override_front else 1.65
                assert all(air>12. and 1.1<gain<end and abs(end-target)<.001 for air,gain,end in states)
                assert all(abs(a-b)<.001 for a,b in zip(*states))
                u.log(f"GENESIS_FRONT_PAIR wind_and_swell={states}")
                for w, island in zip((host,peer),islands):
                    stamp = gs.get_game_state(w).get_server_world_time_seconds()
                    tide = next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                                if c.get_name()=="Tide").get_material(0)
                    offset = tide.get_scalar_parameter_value("TimeOffset")
                    speed = tide.get_vector_parameter_value("WindVelocity")
                    speed = (speed.r**2+speed.g**2)**.5
                    gain = tide.get_scalar_parameter_value("SwellGain")
                    u.log(f"GENESIS_FRONT_CLOCK age={stamp-now:.4f} offset={offset:.4f} "
                          f"air={speed:.3f} material={gain:.3f} model={island.swell_at(stamp):.3f}")
                    assert abs(speed-island.wind_at(stamp).length()) < .05
                    assert abs(stamp-now)<.25 and abs(stamp-gs.get_time_seconds(w)-offset)<.25
                    assert abs(gain-island.swell_at(stamp)) < .035
                    if override_front:
                        assert abs(speed-14.863)<.02 and 1.2<gain<1.25
            assert (here-local.get_actor_location()).length() > 350
            if steady_grass:
                # Delay measurement until after the last wind key and sprint.
                u.SystemLibrary.execute_console_command(host,"CsvProfile START",local.get_controller())
                grass_start=now
                after=now+8.5
                return
            if creek_lenses:
                assert paired_face and not paired_moon and "-unattended" in options
                place_creek_lenses((host,peer),now)
                after=now+.75
                return
            u.log("GENESIS_PAIR PASS local listen server and remote client")
            finish()
        stage += 1
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_PAIR FAIL")
        finish()

handle = u.register_slate_post_tick_callback(tick)
try:
    options = u.SystemLibrary.get_command_line()
    if any(flag in options for flag in ("-ClearTrial","-OpaqueTrial","-CloudBudget","-NoCloudShadow")):
        assert "-unattended" in options and pair_audit
        world = u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
        if "-ClearTrial" in options:
            layer = gs.get_actor_of_class(world,u.VolumetricCloud)
            layer.set_actor_hidden_in_game(True)
        if "-CloudBudget" in options or "-NoCloudShadow" in options:
            light = gs.get_actor_of_class(world,u.DirectionalLight).get_component_by_class(u.DirectionalLightComponent)
            if "-CloudBudget" in options:
                light.set_editor_property("cloud_shadow_map_resolution_scale",.25)
                light.set_editor_property("cloud_shadow_ray_sample_count_scale",.5)
            else:
                light.set_editor_property("cast_cloud_shadows", False)
        if "-OpaqueTrial" in options:
            island = gs.get_actor_of_class(world,u.Island)
            island.set_editor_property("spruce_override",u.load_asset("/Game/UnwrittenLands/Environment/M_BreezeSpruce"))
    settings = level.get_play_settings()
    settings.set_editor_property("play_net_mode", u.PlayNetMode.PIE_LISTEN_SERVER)
    settings.set_editor_property("run_under_one_process",True)
    settings.set_editor_property("play_number_of_clients",2)
    settings.set_editor_property("launch_separate_server",False)
    level.editor_request_begin_play_with_settings(settings)
except Exception:
    u.log_error(traceback.format_exc())
    u.log("GENESIS_PAIR FAIL")
    finish()
