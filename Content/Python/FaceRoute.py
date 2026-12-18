"""Dedicated editor only. -FiveFaces -FaceRoute -FaceShots or -FaceAudit."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

options = u.SystemLibrary.get_command_line()
classic="-ClassicCoast" in options
views="reference_views" if classic else "windward_views"
crosswind="crosswind_view" if classic else "windward_crosswind"
assert all(k in options for k in ("-unattended","-FiveFaces","-FaceRoute"))
shots = "-FaceShots" in options
audit = "-FaceAudit" in options
assert shots != audit
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
if "-GlintTrial" in options:
    assert shots and "-WaymarkTest" in options
    coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    assert coast.get_editor_property("ocean_material").get_name()=="MI_Lace"
    coast.set_editor_property("sun_glint_scale",.76)
moon = "-MoonRoute" in options
rain = "-RainRoute" in options
wet_route = "-WetRoute" in options
assert not wet_route or rain
dry_reference = "-DrySurfaces" in options
assert not dry_reference or (wet_route and "-WetTrial" not in options)
if "-WetTrial" in options or dry_reference:
    assert rain
    coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    materials=("MI_DuneFloor","MI_WildSea") if dry_reference else ("MI_RainGround","MI_RainSea")
    for prop,name in zip(("terrain_material","ocean_material"),materials):
        mat=u.load_asset("/Game/UnwrittenLands/Environment/"+name)
        assert mat
        coast.set_editor_property(prop,mat)
if "-SpreadTrial" in options or "-StormTrial" in options:
    coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    storm="-StormTrial" in options
    for slot,name in (("spruce_override","MI_CanopyFir"),("grass_override","M_CanopyGrass"),
                      ("ocean_material","MI_StormWake" if storm else "MI_SpreadSea"),
                      ("terrain_material","MI_WildFloor" if storm else "MI_RainGround")):
        asset=u.load_asset("/Game/UnwrittenLands/Environment/"+name)
        assert asset
        coast.set_editor_property(slot,asset)
if "-RainTrial" in options:
    assert rain
    coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    faces=coast.get_editor_property("faces")
    for slot,strength in ((2,.58),(3,1.)):
        profile=faces[slot].copy()
        profile.set_editor_property("rain",strength)
        faces[slot]=profile
    coast.set_editor_property("faces",faces)
if moon:
    coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    if "-MoonShadows" in options:
        coast.set_editor_property("night_shadow_gamma",1.23)
    if "-MoonGlint" in options:
        coast.set_editor_property("moon_specular",.7)
    if "-MoonClouds" in options:
        coast.set_editor_property("moon_cloud_resolution",.75)
if "-CrossTrial" in options or "-CrossMid" in options:
    assert "-WildTrial" not in options and "-OriginalWind" not in options
    coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    sea=u.load_asset("/Game/UnwrittenLands/Environment/MI_CrossSea")
    assert sea
    coast.set_editor_property("ocean_material",sea)
if "-WildTrial" in options:
    assert "-OriginalWind" not in options
    coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    for slot,name in (("spruce_override","MI_WildFir"),("grass_override","M_WildGrass"),
                      ("ocean_material","MI_WildSea")):
        asset=u.load_asset("/Game/UnwrittenLands/Environment/"+name)
        assert asset
        coast.set_editor_property(slot,asset)
if "-OriginalWind" in options:
    coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    coast.set_editor_property("spray_material",None)
    for slot,name in (("spruce_override","MI_OpenFir"),("grass_override","M_BreezeGrass"),
                      ("ocean_material","MI_GoldenCoast")):
        asset=u.load_asset("/Game/UnwrittenLands/Environment/"+name)
        assert asset
        coast.set_editor_property(slot,asset)
deadline = time.monotonic()+90.
done = False
start = None
events = [(0.2,"G"),(1.0,"G"),(1.8,"P"),(2.0,"T")]
if audit:
    events.append((12.7,"begin"))
for i in range(8):
    events.extend([(13.+i*2.5,"Period"),(14.85+i*2.5,i)])
events.extend([(33.,"Period"), (33.5,"walk"), (36.,"stop"), (37.,"finish")])
sequence = "-FaceSequence" in options
motion = "-WindMotion" in options
if rain:
    assert not sequence and not motion and not moon
    events=events[:2]+[(1.3,"J"),(1.8,"Three"),(2.5,"front"),(3.,"Comma")]
    if audit:
        events.append((3.5,"begin"))
    events.extend([(9.5,("settled",2)),(10.,8),(10.6,8),(11.2,"Four"),
                   (19.,("settled",3)),(19.5,8),(20.,8),(20.6,"Y"),
                   (23.2,8),(24., "Y"),(26.8,8),(27.5,"Comma"),(28.,"Period"),
                   (30.,0),(31.,"One"),(39.,("settled",0)),(39.5,0),
                   (40.,"Comma"),(40.3,"Comma"),(40.7,"walk"),(43.2,"stop"),(44.2,"finish")])
    if wet_route:
        events=events[:3]+[(1.8,"One"),(2.6,"Period"),(3.,"Period"),(3.4,"Period"),(3.8,"Period")]
        if audit:
            events.append((4.,"begin"))
        events.extend([(9.4,"dry"),(10.,3),(11.2,"Four"),(12.,"front"),
                       (19.,("settled",3)),(19.5,3),(20.,"Comma"),(20.6,"Y"),
                       (23.1,"storm"),(23.2,8),(23.8,8),(24.4,8),(25.,"Y"),
                       (27.8,8),(28.5,"Comma"),(29.,"Period"),(29.4,"Period"),
                       (29.8,"Period"),(30.2,"Period"),(31.,"clear"),
                       (39.,("settled",0)),(39.2,"retained"),(39.5,3),
                       (44.5,"drying"),(45.,3),(45.5,"Comma"),(45.9,"Comma"),
                       (46.5,"walk"),(49.,"stop"),(50.,"finish")])
if moon:
    assert not sequence and not motion
    events[3:4]=[(2.,"Five"),(11.,("settled",4))]
    events[-1:]=[(36.5,"One"),(44.,("settled",0)),(44.5,"finish")]
dial = "-WindDial" in options
water_burst = "-WaterBurst" in options
assert not water_burst or (dial and shots)
assert not dial or (motion and "-NoAir" not in options)
if motion:
    assert not sequence
    events=events[:3]+[(2.0,"Four")]
    if audit:
        events.append((2.1,"begin"))
    cursor=10.
    if "-GustProbe" in options:
        assert shots
        events.append((9.6,"probe"))
    if dial:
        events.append((cursor,"Comma"))
        for j in range(10):
            events.append((cursor+1.6+.4*j,8))
        events.append((cursor+5.9,"Comma"))
        cursor+=6.5
    for i in range(8):
        events.append((cursor,"Period"))
        if dial and i==0:
            events.extend([(cursor+1.,"Y"),(cursor+3.6,("speed",0.)),
                           (cursor+4.,"RightBracket"),(cursor+6.4,("speed",2.)),
                           (cursor+6.6,"LeftBracket"),(cursor+7.3,"Y"),
                           (cursor+9.8,("speed",17.709))])
            cursor+=10.
        if i in (0,3,4,5):
            for j in range(10):
                events.append((cursor+1.6+.4*j,i))
            cursor+=5.9
        else:
            cursor+=.6
    events.extend([(cursor,"Period"),(cursor+.5,"walk"),(cursor+3.,"stop"),(cursor+4.,"finish")])
    if water_burst:
        # Keep the same clock and first camera as the full route.
        events=[event for event in events if event[0]<16.]
        events.extend([(16.5,"walk"),(19.,"stop"),(20.,"finish")])
if sequence:
    deadline = time.monotonic()+185.
    events = events[:3]
    if audit:
        events.append((2.2,"begin"))
    cursor = 2.5
    for which, key in enumerate(("One","Two","Three","Four","Five")):
        events.append((cursor,key))
        events.append((cursor+7.6,("settled",which)))
        for i in range(8):
            events.extend([(cursor+8.+i*1.6,"Period"),(cursor+9.2+i*1.6,i)])
        events.append((cursor+20.8,"Period"))
        cursor+=21.4
    events.extend([(cursor,"Four"),(cursor+1.,"reverse"),(cursor+2.,"walk"),
                   (cursor+4.5,"stop"),(cursor+5.5,"finish")])


def finish():
    global done, deadline
    done = True
    deadline = time.monotonic()+12.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def tick(dt):
    global start, origin
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            u.log("GENESIS_FACE DEFER player launched")
            finish()
            return
        if time.monotonic()>deadline:
            raise RuntimeError("Reference route timeout")
        world = editor.get_game_world()
        if not world:
            return
        pawn = gs.get_player_character(world,0)
        now = gs.get_time_seconds(world)
        if now<1 or not pawn or not pawn.get_controller():
            return
        pc = pawn.get_controller()
        def send(cmd):
            u.SystemLibrary.execute_console_command(world,cmd,pc)
        def tap(key):
            send("Input.+key "+key)
            send("Input.-key "+key)
        island = gs.get_actor_of_class(world,u.Island)
        if start is None:
            recipe=island.get_editor_property("recipe")
            assert recipe.get_editor_property("seed")==(109 if classic else 1166)
            assert recipe.get_editor_property("version") in ((2,) if classic else (5,6,7))
            assert len(island.get_editor_property(views))==8
            if not classic:
                assert len(island.trace_creek_course())>10
            if sequence or motion or moon or rain:
                assert len(island.get_editor_property("faces"))==5
                island.set_editor_property("transition_seconds",4.)
                if "-NoAir" in options:
                    island.set_editor_property("wind_velocity",u.Vector2D(0.,0.))
                if "-NoSpray" in options:
                    island.set_editor_property("spray_density",0.)
                if "-CrossTrial" in options or "-CrossMid" in options:
                    sea=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                             if c.get_name()=="Tide").get_material(0)
                    assert abs(sea.get_scalar_parameter_value("CrossChop")-1.)<.001
                    if "-CrossMid" in options:
                        sea.set_scalar_parameter_value("CrossChop",.65)
                    u.log(f"GENESIS_CROSS strength={sea.get_scalar_parameter_value('CrossChop'):.2f}")
                if "-NoFlutter" in options:
                    changed=0
                    for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
                        mat=batch.get_material(0)
                        if isinstance(mat,u.MaterialInstanceDynamic):
                            assert mat.get_scalar_parameter_value("Flutter")>0.
                            mat.set_scalar_parameter_value("Flutter",0.)
                            assert mat.get_scalar_parameter_value("Flutter")==0.
                            changed+=1
                    assert changed==2
                    u.log("GENESIS_FLUTTER disabled for both foliage materials")
            start = now
            origin = pawn.get_actor_location()
        if now-start < events[0][0]:
            return
        _,key = events.pop(0)
        if key in ("dry","storm","clear","retained","drying"):
            soil=island.get_component_by_class(u.GenesisTerrain).get_material(0)
            tide=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                      if c.get_name()=="Tide").get_material(0)
            amount=island.ground_wetness(now)
            if dry_reference:
                assert soil.get_name()=="MI_DuneFloor"
                assert tide.get_editor_property("parent").get_name()=="MI_WildSea"
                applied=ripple=0.
            else:
                applied=soil.get_scalar_parameter_value("GroundWetness")
                ripple=tide.get_scalar_parameter_value("RainIntensity")
                assert abs(amount-applied)<.016
            if key=="dry":
                assert amount==0. and ripple==0.
            elif key=="storm":
                assert island.wind_at(now).length()<.01 and amount>.6 and (dry_reference or ripple>.2)
            elif key=="clear":
                assert island.select_face(0)
                assert abs(island.ground_wetness(now)-amount)<.001
            else:
                assert ripple==0. and .4<amount<.92
                assert island.ground_wetness(now+10.)<amount
            u.log(f"GENESIS_WET {key} wet={amount:.4f} ground={applied:.4f} impacts={ripple:.4f}")
        elif key=="front":
            assert island.wind_at(now).length()>(4. if wet_route else 6.4)
            assert island.rain_at(origin,now)==0.
            assert pc.get_hud().get_editor_property("show_gusts")
            u.log("GENESIS_RAIN dry leading edge")
        elif key=="probe":
            # Query a settled profile in server time. Do not include this
            # diagnostic or any screenshot readback in performance runs.
            from math import sqrt
            points=[u.Vector(100.*(3*x-y)/sqrt(10),100.*(x+3*y)/sqrt(10),0.)
                    for x,y in ((0,0),(.5,.4),(5,-4),(12,18),(-22,15),(33,0),(0,-42),(57,35),(-71,-30))]
            for j in range(1800):
                row=[island.gust_at(p,20.+j*.1,0.) for p in points]
                assert all(0.<=v<=1. for v in row)
                u.log("GENESIS_FLOW "+" ".join(f"{v:.7f}" for v in row))
        elif isinstance(key,tuple) and key[0]=="speed":
            speed=island.wind_at(now).length()
            assert abs(speed-key[1])<.01 and abs(island.swell_at(now)-1.88)<.01
            mats=[c.get_material(0) for c in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
                  if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
                  and c.get_editor_property("static_mesh")!=island.get_editor_property("boulder")]
            mats.append(next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                             if c.get_name()=="Tide").get_material(0))
            assert len(mats)>=3
            for mat in mats:
                velocity=mat.get_vector_parameter_value("WindVelocity")
                assert abs((velocity.r**2+velocity.g**2)**.5-speed)<.01
            u.log(f"GENESIS_DIAL speed={speed:.3f} surfaces={len(mats)} swell={island.swell_at(now):.3f}")
        elif isinstance(key,tuple):
            goal=island.get_editor_property("faces")[key[1]]
            sample=island.climate_at(now)
            tide=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                      if c.get_name()=="Tide").get_material(0)
            assert sample.get_editor_property("title")==goal.get_editor_property("title")
            for prop in ("wind","swell","gust","fog","foam","light","cloud_cover","moon","rain"):
                assert abs(sample.get_editor_property(prop)-goal.get_editor_property(prop))<.0001, prop
            assert abs(tide.get_scalar_parameter_value("SwellGain")-island.swell_at(now))<.003
            assert abs(tide.get_scalar_parameter_value("FoamStrength")-sample.get_editor_property("foam"))<.003
            pitch=gs.get_actor_of_class(world,u.DirectionalLight).get_actor_rotation().pitch
            assert abs(pitch+sample.get_editor_property("elevation"))<.05
            if rain:
                local=island.rain_at(gs.get_player_camera_manager(world,0).get_camera_location(),now)
                wet=key[1] in (2,3)
                assert (local>0.)==wet
                spray,=island.get_components_by_class(u.Spindrift)
                assert spray.is_mesh_section_visible(1)==wet
                u.log(f"GENESIS_RAIN slot={key[1]} local={local:.3f} visible={wet}")
            if key[1]==4 or moon:
                night=key[1]==4
                light,=island.get_components_by_class(u.DirectionalLightComponent)
                meter,=island.get_components_by_class(u.PostProcessComponent)
                assert abs(meter.get_editor_property("blend_weight")-float(night))<.001
                assert abs(light.get_editor_property("intensity")-island.get_editor_property("moon_lux")*night)<.001
                direction=light.get_forward_vector()
                assert (direction+u.Rotator(pitch=island.get_editor_property("moon_elevation"),
                                            yaw=island.get_editor_property("moon_bearing")).to_vector()).length()<.001
                stars,=[c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                        if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
                        and c.get_material(0).get_editor_property("parent")==island.get_editor_property("night_sky_material")]
                assert stars.is_visible()==night
                u.log(f"GENESIS_NIGHT night={night} light={direction} exposure={island.get_editor_property('night_exposure_ev')}")
            u.log(f"GENESIS_TARGET index={key[1]} speed={island.wind_at(now).length():.3f} sea={island.swell_at(now):.3f} pitch={pitch:.2f}")
        elif key=="reverse":
            before=island.wind_at(now).length(),island.swell_at(now)
            assert island.select_face(0)
            after=island.wind_at(now).length(),island.swell_at(now)
            assert all(abs(a-b)<.001 for a,b in zip(before,after))
            u.log(f"GENESIS_REVERSAL before={before} after={after}")
        elif isinstance(key,int):
            camera=gs.get_player_camera_manager(world,0)
            view=(island.get_editor_property(crosswind) if key==8
                  else island.get_editor_property(views)[key])
            target=island.get_actor_location()+view.get_editor_property("location")
            error=(camera.get_camera_location()-target).length()
            angle=camera.get_camera_rotation()
            desired=view.get_editor_property("rotation")
            u.log(f"GENESIS_FACE index={key} cm={error:.3f} angle={angle} t={now-start:.3f}")
            assert error<.5 and abs(angle.pitch-desired.pitch)<.1 and abs((angle.yaw-desired.yaw+180)%360-180)<.1
            assert (origin-pawn.get_actor_location()).length()<5.
            if motion and key==3:
                for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
                    material=batch.get_material(0)
                    if isinstance(material,u.MaterialInstanceDynamic):
                        wind=material.get_vector_parameter_value("WindVelocity")
                        u.log(f"GENESIS_BEND mesh={batch.get_editor_property('static_mesh').get_name()} wind={wind.r:.2f}/{wind.g:.2f} bend={material.get_scalar_parameter_value('BendCm'):.2f}")
            if shots:
                tap("O")
        elif key=="begin":
            send("CsvProfile Start")
        elif key=="walk":
            assert pc.get_view_target()==pawn
            send("Input.+key W")
        elif key=="stop":
            send("Input.-key W")
            if audit:
                send("CsvProfile Stop")
            if shots:
                tap("O")
        elif key=="finish":
            dist=(pawn.get_actor_location()-origin).length()
            assert dist>300 and pawn.character_movement.is_moving_on_ground()
            count=10 if water_burst else 50 if dial else 40 if sequence or motion else 8
            u.log(f"GENESIS_FACE PASS samples={count} travel_cm={dist:.1f}")
            finish()
        else:
            tap(key)
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_FACE FAIL")
        finish()


level.editor_request_begin_play()
token=u.register_slate_post_tick_callback(tick)
