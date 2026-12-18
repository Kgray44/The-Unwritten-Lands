"""Trace the rendered stream, wade at its nearest crossing and check both banks."""
import math
import hashlib
import struct
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args=u.SystemLibrary.get_command_line()
assert all(flag in args for flag in ("-CreekReview","-WaymarkTest","-unattended"))
timing="-WakeProfile" in args
side_view="-WakeSide" in args
step_review="-StepReview" in args
foot_survey="-FootSurvey" in args
foam_cost="-FleckCost" in args
if foam_cost:
    assert not any(s in args for s in ("-CheckFleckWater","-StreamFoamAudit","-FootSurvey",
                                      "-CoastShots","-Deterministic","-benchmark","-fps="))
if foot_survey:
    assert step_review and "-StepBurst" not in args and "-OutletSaved" in args
    assert "-Deterministic" in args and "-fps=60" in args and "-CoastShots" in args
step_burst="-StepBurst" in args
# The 60 Hz review enters the return pocket after turning upstream.
# Use the measured leading ball offset relative to the starting capsule.
# The unconstrained walk has a different cadence and approach.
return_stride=u.Vector(-19.6,-11.2,0.) if step_burst else u.Vector(31.,14.,0.)
if step_burst:
    assert step_review and "-Deterministic" in args and "-fps=60" in args
compare_jet="-CompareJet" in args
outlet_cost="-OutletCost" in args
outlet_faces="-OutletFaces" in args
blend_review="-OutletBlendReview" in args
lace_review="-OutletLaceReview" in args
spray_review="-OutletSprayReview" in args
ring_sweep="-RingSweep" in args
if ring_sweep:
    assert spray_review
if spray_review:
    assert outlet_faces and not (blend_review or lace_review)
    assert "-Deterministic" in args and "-OutletSprayAudit" in args
if "-HideOutletSpray" in args:
    assert spray_review
if "-HardFoamJoin" in args:
    assert spray_review and "-HideOutletSpray" not in args
if "-HardRainJoin" in args:
    assert spray_review and not any(p in args for p in ("-HideOutletSpray","-HardFoamJoin","-HideWaterBeads"))
if blend_review or lace_review:
    assert outlet_faces and "-Deterministic" in args
    assert not (blend_review and lace_review)
if outlet_cost or outlet_faces:
    assert outlet_cost!=outlet_faces and not compare_jet
    assert all(flag in args for flag in ("-OutletReview","-OutletSaved","-FaceControls"))
    assert ("-CoastShots" in args)==outlet_faces
if compare_jet:
    assert all(flag in args for flag in ("-OutletReview","-OutletSaved","-CoastShots"))
if step_review:
    assert "-WakeReview" in args and "-WadeTest" in args and not side_view and not timing
pullback="-StreamPullback" in args
creek_faces="-CreekFaces" in args
rain_sequence="-CreekRainSequence" in args
rain_profile="-CreekRainProfile" in args
overhead="-CreekOverhead" in args
if overhead:
    assert creek_faces
if rain_sequence:
    assert creek_faces
night_start="-DirectMoon" in args
night_frames=6 if "-MoonSequence" in args else 1
if rain_profile:
    assert creek_faces and not (rain_sequence or night_start) and night_frames==1
night_cut="-MoonHistoryCut" in args
if night_cut:
    assert night_frames==6 and u.SystemLibrary.get_console_variable_int_value("r.Test.CameraCut")==0
if night_start or night_frames>1:
    assert creek_faces
if creek_faces:
    assert pullback and "-FaceControls" in args
if pullback:
    assert all(flag in args for flag in ("-WakeReview","-Deterministic","-CoastShots"))
    assert not side_view and not timing
if side_view:
    assert not timing and "-WakeReview" in args and "-CoastShots" in args
if timing:
    assert "-WakeReview" in args and "-WadeTest" in args and "-CoastShots" not in args
editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
level=u.get_editor_subsystem(u.LevelEditorSubsystem)
gs=u.GameplayStatics
if player_launched():
    u.log("GENESIS_RILL DEFER player before setup")
    u.SystemLibrary.quit_editor()
    raise SystemExit
bank_version=next((int(word.split("=")[1]) for word in args.split() if word.startswith("-BankVersion=")),None)
if bank_version is not None:
    assert bank_version in (3,4,5,6,7) and not player_launched()
    gs.get_actor_of_class(editor.get_editor_world(),u.Island).set_editor_property("new_world_version",bank_version)
drainage_views="-DrainageViews" in args
river_film="-WatershedFilm" in args
if river_film:
    assert drainage_views and "-OutletSaved" in args and "-fps=24" in args and "-RenderOffscreen" in args
river_frame=0
survey_seed=next((int(s.split("=")[1]) for s in args.split() if s.startswith("-DrainageSeed=")),None)
if survey_seed is not None:
    assert drainage_views and not player_launched()
    actor=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
    recipe_copy=actor.get_editor_property("recipe").copy()
    recipe_copy.set_editor_property("seed",survey_seed)
    actor.set_editor_property("recipe",recipe_copy)
shelf_view=next((word.split("=")[1] for word in args.split() if word.startswith("-ShelfView=")),None)
water_trials={"-EstuaryTrial":"M_Estuary","-WakeTrial":"M_CreekWake",
              "-StreamersTrial":"M_CreekStreamers","-GlintTrial":"M_CreekGlints",
              "-StormGlintTrial":"M_CreekStorm","-CreekRainTrial":"M_CreekRain","-RainDriftTrial":"M_CreekDrift",
              "-FacetTrial":"M_CreekFacets"}
water_selected=[name for flag,name in water_trials.items() if flag in args]
saved_water=[name for flag,name in (("-StreamersSaved","M_CreekStreamers"),("-GlintSaved","M_CreekGlints"),
                                   ("-StormGlintSaved","M_CreekStorm"),("-CreekRainSaved","M_CreekRain"),
                                   ("-RainDriftSaved","M_CreekDrift"),("-FacetSaved","M_CreekFacets"),
                                   ("-OutletSaved","M_RiverOutlet"))
             if flag in args]
assert len(water_selected)+len(saved_water)<=1
expected_water=next(iter(water_selected+saved_water),None)
if "-SurveyFlatLimb" in args:
    # Isolated PIE control only. Change one expression in memory, never save.
    try:
        assert foot_survey and expected_water=="M_RiverOutlet" and "-RenderOffscreen" in args
        assert not any(s in args for s in ("-SurveyWake","-HideLegFoam","-FleckShower"))
        master=u.load_asset("/Game/UnwrittenLands/Environment/M_RiverOutlet")
        mel=u.MaterialEditingLibrary
        shade=mel.get_material_property_input_node(master,u.MaterialProperty.MP_BASE_COLOR)
        body=shade.get_editor_property("code").replace("\r","")
        assert hashlib.sha256(body.encode()).hexdigest()=="f7ad21d3710d9c62fafe41df2e17771d4f941b483529ee4677a799354cf18da4"
        term="slope+=wadeSlope*Relief;"
        assert body.count(term)==1 and not player_launched()
        shade.set_editor_property("code",body.replace(term,""))
        assert not mel.recompile_material(master)
        u.log("GENESIS_LIMB_SLOPE trial=0")
    except Exception:
        u.log_error(traceback.format_exc())
        u.SystemLibrary.quit_editor()
        raise
if water_selected:
    mat=u.load_asset("/Game/UnwrittenLands/Environment/"+water_selected[0])
    assert mat
    gs.get_actor_of_class(editor.get_editor_world(),u.Island).set_editor_property("creek_material",mat)
bank_trials={"-CreekTrial":"MI_Riverbed","-SedimentTrial":"MI_Alluvium",
             "-LoamTrial":"MI_Loam","-DepositTrial":"MI_StreamDeposits"}
selected=[name for flag,name in bank_trials.items() if flag in args]
if selected:
    assert len(selected)==1
    mat=u.load_asset("/Game/UnwrittenLands/Environment/"+selected[0])
    assert mat
    gs.get_actor_of_class(editor.get_editor_world(),u.Island).set_editor_property("bank_material",mat)
deadline=time.monotonic()+(165. if foot_survey else 110. if blend_review or lace_review else 85.)
stage=0
done=False


def cross_sections(island,sections,stamp):
    # Signed, including the return currents. Convert cm^3/s to m^3/s.
    flux=[]
    for _,a,b in sections:
        dx,dy=b.x-a.x,b.y-a.y
        length=math.hypot(dx,dy)
        side=u.Vector(-dy/length,dx/length,0.)
        section=0.
        for j in range(-50,51):
            w=island.water_at((a+b)*.5+side*(j*8.),stamp)
            if w.valid and w.is_creek:
                v=w.particle_velocity
                section+=8.*w.mean_depth*(v.x*dx+v.y*dy)/(length*1.e6)
        flux.append(section)
    assert min(flux)>0.
    return flux


def check_flux(island,stamp):
    saturation=island.ground_wetness(stamp)
    supply=(1.+.2*saturation)*(1.+.125*saturation)
    actual=cross_sections(island,flow_sections,stamp)
    errors=[abs(a/(b*supply)-1.) for a,b in zip(actual,dry_flux)]
    u.log(f"GENESIS_WET_FLUX n={len(actual)} wet={saturation:.4f} rate={dry_jet*supply:.5f} "
          f"mean={sum(actual)/len(actual):.5f} mean_error={sum(errors)/len(errors):.5f} peak={max(errors):.5f}")
    assert sum(errors)/len(errors)<.015 and max(errors)<.06
    return saturation


def finish():
    global deadline,done
    done=True
    deadline=time.monotonic()+10
    if level.is_in_play_in_editor():
        level.editor_request_end_play()

def tick(dt):
    global stage,start,done,mid,along,across,yaw,dry_depth,views,anchor,capture,mouth,end_yaw
    global footfalls,case,shot,eye,stream,contact,stamp,delay,settle,eddy_axis
    global aim,ray,film,night_left,rain_frame,rain_samples
    global tide,jet,freeze,phase
    global blends,settings,lace_default,lace_frame
    global dry_flux,flow_sections,dry_jet,tidal_points,spray_frame
    global survey,river_frame
    if done:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            u.log("GENESIS_RILL DEFER player")
            finish()
            return
        assert time.monotonic()<deadline,stage
        world=editor.get_game_world()
        if not world or gs.get_time_seconds(world)<2.:
            return
        pawn=gs.get_player_character(world,0)
        if not pawn or not pawn.get_controller():
            return
        pc=pawn.get_controller()
        island=gs.get_actor_of_class(world,u.Island)
        now=gs.get_time_seconds(world)
        def send(cmd):
            u.SystemLibrary.execute_console_command(world,cmd,pc)
        def look(degrees,pitch):
            pc.set_control_rotation(u.Rotator(roll=0.,pitch=pitch,yaw=degrees))
        def stand(p):
            pawn.set_actor_location(u.Vector(p.x,p.y,island.sample_environment(p).floor_z+117.),False,True)
        def check_shingle(wet):
            stones,=[c for c in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
                     if c.get_editor_property("static_mesh")==island.get_editor_property("boulder")
                     and c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION]
            mat=stones.get_material(0)
            assert isinstance(mat,u.MaterialInstanceDynamic)
            assert mat.get_editor_property("parent")==island.get_editor_property("boulder_override")
            for param,value in (("LichenCover",.12),("VeinWidth",.4),("StoneRelief",.65),
                                ("GroundWetness",.28+.72*wet)):
                assert abs(mat.get_scalar_parameter_value(param)-value)<.01,param
            u.log(f"GENESIS_WASHED rain_wetness={wet:.3f} stone={mat.get_scalar_parameter_value('GroundWetness'):.3f}")
        if not stage:
            route=island.trace_creek_course()
            assert len(route)>3
            recipe=island.get_editor_property("recipe")
            if bank_version is not None:
                assert recipe.get_editor_property("version")==bank_version
            if survey_seed is not None:
                assert recipe.get_editor_property("seed")==survey_seed
            surface=island.get_editor_property("creek_material")
            if expected_water:
                assert surface.get_name()==expected_water
            if pullback:
                # Change only a PIE instance. Use a separate full replay for
                # each control so exposure and temporal history can settle.
                film=next(c.get_material(0) for c in island.get_components_by_class(u.ProceduralMeshComponent)
                          if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
                          and c.get_material(0).get_editor_property("parent")==surface)
                bank=island.get_component_by_class(u.GenesisTerrain).get_material(0)
                assert isinstance(bank,u.MaterialInstanceDynamic)
                if expected_water in ("M_CreekStorm","M_CreekRain","M_CreekDrift","M_CreekFacets","M_RiverOutlet"):
                    for pin,value in (("RainScatter",.42),("WaterSpecular",.21)):
                        assert abs(film.get_scalar_parameter_value(pin)-value)<1.e-5
                        u.log(f"GENESIS_STORM {pin}={value:.4f}")
                assert not ("-NoWaterRelief" in args and "-NoGrainRelief" in args)
                for mat,pin,flag in ((film,"Relief","-NoWaterRelief"),(bank,"GrainRelief","-NoGrainRelief")):
                    old=mat.get_scalar_parameter_value(pin)
                    assert old>0.
                    if flag in args:
                        mat.set_scalar_parameter_value(pin,0.)
                    new=mat.get_scalar_parameter_value(pin)
                    assert new==(0. if flag in args else old)
                    u.log(f"GENESIS_GLINT material={surface.get_name()} {pin}={new:.4f}")
            if selected:
                assert island.get_editor_property("bank_material").get_name()==selected[0]
            elif "-DepositBed" in args:
                assert island.get_editor_property("bank_material").get_name()=="MI_StreamDeposits"
            elif "-LoamBed" in args:
                assert island.get_editor_property("bank_material").get_name()=="MI_Loam"
            elif "-SortedBed" in args:
                assert island.get_editor_property("bank_material").get_name()=="MI_Alluvium"
            if "-SlateStudy" in args or "-DepositTrial" in args or "-DepositBed" in args:
                soil=island.get_component_by_class(u.GenesisTerrain).get_material(0)
                assert isinstance(soil,u.MaterialInstanceDynamic)
                value=soil.get_scalar_parameter_value
                assert abs(value("SlateContrast")-.53)<.001
                cover=value("GravelCover")
                if "-SlateStudy" in args:
                    assert island.get_editor_property("bank_material").get_name()=="MI_Loam"
                    soil.set_scalar_parameter_value("SlateContrast",.32)
                    assert abs(value("SlateContrast")-.32)<.001
                else:
                    assert abs(value("SedimentVariety")-1.)<.001
                assert abs(value("GravelCover")-cover)<.001
                u.log(f"GENESIS_SLATE contrast={value('SlateContrast'):.3f} cover={cover:.3f}")
            u.log("GENESIS_RILL recipe "+str(tuple(recipe.get_editor_property(name)
                                                   for name in ("seed","radius","relief","version"))))
            assert not island.sample_environment(pawn.get_actor_location()).water.valid
            choices=[]
            returns=[]
            checks=reverse=0
            fingerprint=hashlib.sha256()
            channel=hashlib.sha256()
            def record(point):
                # Pin water to one time for comparison across editor starts.
                # Include both dry banks, the carved floor and the tidal seam.
                s=island.sample_environment(point)
                w=island.water_at(point,2.)
                n,v=w.normal,w.particle_velocity
                channel.update(struct.pack("<3?6d",w.valid,w.is_creek,w.has_swell,
                    s.floor_z,w.mean_depth,w.surface_z,n.x,n.y,n.z))
                fingerprint.update(struct.pack("<3?9d",w.valid,w.is_creek,w.has_swell,
                    s.floor_z,w.mean_depth,w.surface_z,n.x,n.y,n.z,v.x,v.y,v.z))
                return s
            widths=[]
            blocked=0
            stones=None
            for a,b in zip(route,route[1:]):
                for p in (a,(a+b)*.5,b):
                    record(p)
                if b.z<130.:
                    continue
                for j in range(1,8):
                    p=a+(b-a)*(j/8.)
                    sample=island.sample_environment(p)
                    w=sample.water
                    assert w.valid and w.is_creek and not w.has_swell
                    assert 5.<w.mean_depth<65. and abs(w.surface_z-sample.floor_z-w.mean_depth)<.05
                    assert w.normal.z>.5
                    if w.particle_velocity.x*(b.x-a.x)+w.particle_velocity.y*(b.y-a.y)<=0.:
                        # A blocked centre point needs a real obstacle AND
                        # net downstream transport through this exact section.
                        if stones is None:
                            stones=[batch.get_instance_transform(i,True).translation
                                    for batch in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
                                    if batch.get_editor_property("static_mesh").get_name()=="SM_BoulderFit"
                                    and batch.get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION
                                    for i in range(batch.get_instance_count())]
                        distance=min(math.hypot(p.x-q.x,p.y-q.y) for q in stones)
                        half=(b-a)*.5
                        flux=cross_sections(island,[(0,p-half,p+half)],2.)[0]
                        u.log(f"GENESIS_ROCK_SECTION {p} centre={w.particle_velocity} nearest_cm={distance:.1f} net_m3_s={flux:.5f}")
                        assert distance<350. and flux>0.
                        blocked+=1
                    checks+=1
                mid=(a+b)*.5
                dx,dy=b.x-a.x,b.y-a.y
                lateral=u.Vector(-dy,dx,0.)/math.hypot(dx,dy)
                count=0
                for i in range(-40,41):
                    q=mid+lateral*(10.*i)
                    w=island.water_at(q,now)
                    if i%5==0:
                        detail=record(q)
                        assert detail.water.valid==w.valid and detail.water.is_creek==w.is_creek
                        if w.is_creek:
                            assert abs(detail.floor_z+w.mean_depth-w.surface_z)<.05
                            assert (detail.water.particle_velocity-w.particle_velocity).length()<.01
                    if w.valid and w.is_creek:
                        count+=1
                        downstream=w.particle_velocity.x*dx+w.particle_velocity.y*dy
                        reverse+=int(downstream<-500.)
                        if downstream<-500. and w.mean_depth>6.:
                            returns.append((downstream/math.hypot(dx,dy),q,math.degrees(math.atan2(dy,dx))))
                widths.append(count*10)
                if "-ShelfSurvey" in args:
                    # Fixed world positions on both sides of every inland reach.
                    # Include the bar toe, dry shoulder and undisturbed ground.
                    for side in (-1,1):
                        heights=[island.sample_environment(mid+lateral*(side*20.*j)).floor_z
                                 for j in range(31)]
                        assert all(math.isfinite(h) for h in heights)
                        u.log(f"GENESIS_SHELF section={len(choices)} side={side} cm="
                              +",".join(f"{h:.3f}" for h in heights))
                choices.append(((a.x+b.x)**2+(a.y+b.y)**2,a,b))
            u.log(f"GENESIS_RILL reverse={reverse} width_cm={min(widths)}..{max(widths)}")
            assert blocked<checks*.05
            u.log(f"GENESIS_BED digest={fingerprint.hexdigest()}")
            u.log(f"GENESIS_CHANNEL digest={channel.hexdigest()}")
            assert checks>80 and reverse>10 and max(widths)-min(widths)>60
            if drainage_views:
                assert "-CoastShots" in args and len(choices)>25
                assert all(b.z<=a.z+.001 for a,b in zip(route,route[1:]))
                # Walk down the first sustained steep section, then look
                # back over the transition and the first broad bends.
                slope=[(a.z-b.z)/math.hypot(a.x-b.x,a.y-b.y) for _,a,b in choices]
                edge=next((i for i in range(10,len(slope)-10)
                           if max(slope[i:i+8])<.12 and max(slope[:i])>.18),len(slope)//2)
                views=[(k,high) for high in (True,False)
                       for k in (max(2,edge-18),edge,min(edge+19,len(choices)-6))]
                if river_film:
                    # Integrate the signed current on actual wet triangles.
                    # Compare consecutive reaches instead of isolated peaks.
                    flows=cross_sections(island,choices,2.)
                    n=len(flows)//5
                    assert n>3
                    bands=[]
                    for j in range(5):
                        part=flows[len(flows)*j//5:len(flows)*(j+1)//5]
                        bands.append(sum(part)/len(part))
                    tide=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                              if c.get_name()=="Tide").get_material(0)
                    rate=tide.get_vector_parameter_value("RiverJet").b
                    film=next(c.get_material(0) for c in island.get_components_by_class(u.ProceduralMeshComponent)
                        if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
                        and c.get_material(0).get_editor_property("parent")==island.get_editor_property("creek_material"))
                    scale=film.get_scalar_parameter_value("Drift")
                    u.log(f"GENESIS_REACHES sections={len(flows)} bands={bands} outlet={rate:.6f} drift={scale:.4f}")
                    assert abs(film.get_vector_parameter_value("RiverJet").b-rate)<1.e-5
                    if "-CalmCreek" in args:
                        assert abs(rate-.22997)<.0001 and abs(scale-1.)<.0001
                    else:
                        assert all(a<b for a,b in zip(bands,bands[1:])) and bands[4]>bands[0]*1.08 and abs(rate-.39502)<.0002 and abs(scale-1.8)<.0001
                    k=max(range(4,len(slope)-8),key=lambda i:sum(slope[i:i+6]))
                    views=[(k,False),(min(edge+18,len(choices)-6),False)]
                anchor=choices
                pc.toggle_clean_view()
                stage=71
                start=now
                return
            if "-BedFingerprint" in args:
                u.log("GENESIS_BED PASS")
                finish()
                return
            if "-OutletReview" in args:
                assert surface.get_name()==(expected_water or "M_CreekWake")
                mouth=route[-1]
                end_yaw=math.degrees(math.atan2(mouth.y-route[-2].y,mouth.x-route[-2].x))
                # Compare the exposed stream to a point in the same tidal band.
                # An opaque freshwater cap should never be visible at the end.
                tidal=[]
                for i in range(240):
                    water=island.water_at(mouth,i/10.)
                    if recipe.get_editor_property("version")>=5:
                        assert water.valid
                    else:
                        assert not water.is_creek
                    if water.valid:
                        tidal.append(water.surface_z)
                assert len(tidal)>60 and max(tidal)-min(tidal)>10.
                u.log(f"GENESIS_OUTLET sea={len(tidal)} range_cm={max(tidal)-min(tidal):.2f}")
                if outlet_cost or outlet_faces:
                    if spray_review:
                        film=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                                  if c.get_name()=="Tide").get_material(0)
                        assert isinstance(film,u.MaterialInstanceDynamic)
                        default_join=film.get_scalar_parameter_value("OutletFoamJoin")
                        assert 0.<default_join<=1.
                        if "-HardFoamJoin" in args:
                            film.set_scalar_parameter_value("OutletFoamJoin",0.)
                        u.log("GENESIS_FOAM_STRENGTH %.4f"%film.get_scalar_parameter_value("OutletFoamJoin"))
                        channel,=[c.get_material(0) for c in island.get_components_by_class(u.ProceduralMeshComponent)
                                  if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
                                  and c.get_material(0).get_editor_property("parent")==island.get_editor_property("creek_material")]
                        assert 0.<channel.get_scalar_parameter_value("OutletRingFade")<=1.
                        if "-HardRainJoin" in args:
                            channel.set_scalar_parameter_value("OutletRingFade",0.)
                        u.log("GENESIS_RING_STRENGTH %.4f"%channel.get_scalar_parameter_value("OutletRingFade"))
                    heading=math.radians(end_yaw)
                    direction=u.Vector(math.cos(heading),math.sin(heading),0.)
                    if outlet_faces:
                        tidal_points=route[-9:]+[mouth+direction*(i*25.) for i in range(1,85)]
                    stand(mouth-direction*950.)
                    eye=mouth-direction*320.
                    eye.z=island.get_actor_location().z+163.
                    aim=mouth+direction*190.
                    aim.z=island.get_actor_location().z
                    lens=pawn.get_component_by_class(u.CameraComponent)
                    lens.set_absolute(True,True,False)
                    lens.set_world_location_and_rotation(eye,u.MathLibrary.find_look_at_rotation(eye,aim),False,True)
                    pc.toggle_clean_view()
                    island.set_editor_property("transition_seconds",4.)
                    shot=3 if outlet_cost else 0
                    spray_frame=0
                    assert island.select_face(shot)
                    stage=90
                    start=now
                    return
                if "-FluxAudit" in args:
                    flow_sections=choices
                    dry_flux=flux=cross_sections(island,choices,2.)
                    if "-OutletSaved" in args:
                        tide=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                                  if c.get_name()=="Tide").get_material(0)
                        dry_jet=tide.get_vector_parameter_value("RiverJet").b
                        assert dry_jet>0. and island.ground_wetness(2.)<.001
                    mean=sum(flux)/len(flux)
                    dev=sum(abs(x/mean-1.) for x in flux)/len(flux)
                    u.log(f"GENESIS_FLUX n={len(flux)} m3_s={min(flux):.5f}/{mean:.5f}/{max(flux):.5f} mean_deviation={dev:.4f}")
                    direction=mouth-route[-4]
                    direction.z=0.
                    direction=direction/direction.length()
                    points=route[-9:]+[mouth+direction*(i*25.) for i in range(1,85)]
                    gaps=sum(not island.water_at(p,i*.2).valid for i in range(120) for p in points)
                    u.log(f"GENESIS_THROAT samples={len(points)*120} dry={gaps}")
                    assert not gaps and dev<.12
                    if "-OutletSpan" in args:
                        # A single wet centreline can miss a pinched mouth.
                        # Measure both sides at the trough and crest of the
                        # same 24 s interval. Outer sand may legitimately dry.
                        side=u.Vector(-direction.y,direction.x,0.)
                        stations=[mouth+direction*(j*25.) for j in range(85)]
                        low,high=(fn(range(120),key=lambda i:island.water_at(mouth,i*.2).surface_z)
                                  for fn in (min,max))
                        for phase in sorted({low,high,*range(0,120,10)}):
                            widths=[]
                            boundaries=[]
                            for p in stations:
                                half=[]
                                for sign in (-1.,1.):
                                    reach=0
                                    for j in range(1,13):
                                        w=island.water_at(p+side*(j*sign*12.5),phase*.2)
                                        if not w.valid:
                                            break
                                        reach=j
                                    half.append(reach)
                                widths.append(sum(half)*12.5)
                                boundaries.append(island.water_at(p,phase*.2))
                            switches=[abs(a.surface_z-b.surface_z) for a,b in zip(boundaries,boundaries[1:])
                                      if a.is_creek!=b.is_creek]
                            u.log(f"GENESIS_OUTLET_SPAN t={phase*.2:.1f} min_cm={min(widths):.1f} "
                                  f"at_m={widths.index(min(widths))*.25:.2f} crossings={len(switches)} "
                                  f"max_step_cm={max(switches,default=0.):.2f}")
                            assert min(widths)>0. and not boundaries[-1].is_creek
            if shelf_view:
                index,side,offset=map(int,shelf_view.split(","))
                assert 0<=index<len(choices) and side in (-1,1) and 60<=offset<=550
                assert "-FaceControls" in args and "-CoastShots" in args
                _,a,b=choices[index]
                mid=(a+b)*.5
                heading=math.atan2(b.y-a.y,b.x-a.x)
                along=u.Vector(math.cos(heading),math.sin(heading),0.)
                across=u.Vector(-along.y,along.x,0.)*side
                aim=mid+across*offset
                # Hold the same lens target even when the dry bank is cut.
                # The course centre and sampled surface stay fixed across recipes.
                aim.z=island.water_at(mid,now).surface_z+15.
                eye=mid-across*340.-along*((340.+offset)*math.tan(math.radians(20.)))
                eye.z=island.sample_environment(eye).floor_z+150.
                if "-ShelfLow" in args:
                    # Look down the shelf at grazing incidence. Keep the
                    # wet margin and the upper grass seam together in frame.
                    eye=aim-along*280.-across*85.
                    eye.z=island.sample_environment(eye).floor_z+68.
                    aim.z=island.sample_environment(aim).floor_z
                stand(mid-along*760.)
                lens=pawn.get_component_by_class(u.CameraComponent)
                lens.set_absolute(True,True,False)
                lens.set_world_location_and_rotation(eye,u.MathLibrary.find_look_at_rotation(eye,aim),False,True)
                pc.toggle_clean_view()
                island.set_editor_property("transition_seconds",4.)
                assert island.select_face(0)
                start=now
                shot=0
                stage=61
                return
            if "-BankReview" in args:
                if "-ShingleReview" in args:
                    stones=[c for c in island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
                            if c.get_editor_property("static_mesh")==island.get_editor_property("boulder")
                            and c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION]
                    assert len(stones)==1
                    batch=stones[0]
                    count=batch.get_instance_count()
                    tilted=0
                    for i in range(count):
                        transform=batch.get_instance_transform(i,False)
                        q=transform.rotation
                        # z component of the rotated local up direction.
                        up=1.-2.*(q.x*q.x+q.y*q.y)
                        assert 0.<up<=1.
                        tilted+=int(up<.995)
                    u.log(f"GENESIS_SHINGLE_REVIEW count={count} tilted={tilted}")
                    assert 1000<count<1900 and tilted>count*.2
                views=[choices[widths.index(fn(widths))] for fn in (min,max)]
                stage=21
                start=now
                return
            _,a,b=min(choices,key=lambda pair:pair[0])
            mid=(a+b)*.5
            length=math.hypot(b.x-a.x,b.y-a.y)
            along=u.Vector((b.x-a.x)/length,(b.y-a.y)/length,0.)
            across=u.Vector(-along.y,along.x,0.)
            yaw=math.degrees(math.atan2(along.y,along.x))
            if foam_cost:
                from FootSurvey import FoamCost
                survey=FoamCost(island,pawn,mid,along,yaw,now)
                stage=101
                start=now
                return
            if "-WakeReview" in args:
                # Compare actual steps on the same ground and orientation in
                # both material runs. Aim the first stride through the sample.
                speed,eddy,heading=min(returns,key=lambda r:r[0])
                if step_review:
                    # Find a pocket wide enough for a boot and a wet starting
                    # position. Use the measured stride at a fixed input yaw.
                    # Never move the contact or edit the sampled velocity.
                    def room(item):
                        velocity,p,degrees=item
                        theta=math.radians(degrees)
                        origin=island.water_at(p-return_stride,now)
                        if not origin.is_creek or origin.mean_depth<5.:
                            return -1.
                        margin=math.inf
                        offsets=[(0.,0.),(-5.,0.),(5.,0.),(0.,5.),(0.,-5.)]
                        for dx,dy in offsets:
                            w=island.water_at(p+u.Vector(dx,dy,0.),now)
                            if not w.is_creek or w.mean_depth<5.:
                                return -1.
                            v=w.particle_velocity
                            margin=min(margin,-v.x*math.cos(theta)-v.y*math.sin(theta))
                        return margin
                    pockets=returns
                    if step_burst:
                        # Check the water at the refined center too, since it
                        # can be off the transect that supplied the candidate.
                        pockets=[(v,p+u.Vector(dx,dy,0.),angle)
                                 for v,p,angle in sorted(returns,key=room,reverse=True)[:12]
                                 for dx in range(-16,17,4) for dy in range(-12,13,4)]
                    speed,eddy,heading=max(pockets,key=room)
                    u.log(f"GENESIS_WAKE pocket_margin={room((speed,eddy,heading)):.3f}")
                eddy_axis=u.Vector(math.cos(math.radians(heading)),math.sin(math.radians(heading)),0.)
                if step_burst:
                    # The refined aim may be off the initial transect.
                    v=island.water_at(eddy,now).particle_velocity
                    speed=v.x*eddy_axis.x+v.y*eddy_axis.y
                u.log(f"GENESIS_WAKE return_cm_s={speed:.3f}")
                footfalls=[("down",mid,yaw),("up",mid,yaw+180.),("return",eddy,heading)]
                if pullback:
                    footfalls=[footfalls[0],footfalls[-1]]
                    if creek_faces:
                        assert len(island.get_editor_property("faces"))==5
                        island.set_editor_property("transition_seconds",4.)
                        footfalls=footfalls[-1:]
                    pc.toggle_clean_view()
                if side_view or step_review:
                    if side_view:
                        footfalls=footfalls[-1:]*3
                    stream=next(c.get_material(0) for c in island.get_components_by_class(u.ProceduralMeshComponent)
                                if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
                                and c.get_material(0).get_editor_property("parent")==island.get_editor_property("creek_material"))
                    pc.toggle_clean_view()
                    if foot_survey:
                        from FootSurvey import ContactSurvey
                        assert recipe.get_editor_property("seed")==1166
                        survey=ContactSurvey(world,island,pawn,stream,mid,along,yaw,now)
                        stage=100
                        start=now
                        return
                if timing:
                    send("CsvProfile START")
                stage=41
                start=now
                return
            for side in (-1,1):
                assert not island.sample_environment(mid+across*(430.*side)).water.valid
            u.log(f"GENESIS_RILL centre={mid} yaw={yaw} samples={checks}")
            stand(mid+across*290.)
            look(yaw-47.,-37.)
            start=now
            stage=1
            return
        t=now-start
        if stage==101:
            if survey.tick(now,send):
                u.log("GENESIS_FOAM_COST PASS")
                finish()
            return
        if stage==100:
            if survey.tick(now,send):
                u.log("GENESIS_CONTACT_SURVEY PASS")
                finish()
            return
        if spray_review and shot==3 and stage in (90,93) and spray_frame<24:
            # Sample an approaching and receding wave, including the
            # interval before the ordinary 8 s and 10.1 s review shots.
            if t>=4.125+.25*spray_frame:
                assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
                u.log(f"GENESIS_SPRAY_VIEW i={spray_frame} t={now:.4f} hidden={int('-HideOutletSpray' in args)}")
                send("Shot")
                spray_frame+=1
            elif ring_sweep and abs(t-7.3833333)<.108:
                # Include six frames either side of the regular 41.7833 s
                # exposure to follow two rings under the advancing crest.
                assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
                u.log(f"GENESIS_RING_SWEEP t={now:.4f}")
                send("Shot")
        if stage==90 and t>8.:
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
            target=island.get_editor_property("faces")[shot]
            sample=island.climate_at(now)
            for key in ("wind","swell","fog","light","moon","rain"):
                assert abs(sample.get_editor_property(key)-target.get_editor_property(key))<.001,key
            assert island.water_at(mouth,now).valid
            u.log(f"GENESIS_TIDAL_VIEW face={shot} title={target.get_editor_property('title')} eye={eye} t={now:.4f}")
            if outlet_faces:
                gaps=sum(not island.water_at(p,now+i*.2).valid for i in range(120) for p in tidal_points)
                u.log(f"GENESIS_FACE_THROAT face={shot} samples={len(tidal_points)*120} dry={gaps}")
                assert gaps==0
            if outlet_cost:
                send("CsvProfile START")
                start=now
                stage=91
            else:
                send("Shot")
                stage=93
        elif stage==91 and t>12.:
            send("CsvProfile STOP")
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
            assert abs(island.wind_at(now).length()-17.709)<.01
            stage=92
        elif stage==92 and t>13.:
            u.log("GENESIS_TIDAL_COST PASS")
            finish()
        elif stage==93 and t>10.1:
            assert island.water_at(mouth,now).valid
            if lace_review and shot==3:
                film=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                          if c.get_name()=="Tide").get_material(0)
                assert isinstance(film,u.MaterialInstanceDynamic)
                settings=("OutletLaceBreak",)
                lace_default=film.get_scalar_parameter_value(settings[0])
                assert 0.<lace_default<=1. and film.get_vector_parameter_value("RiverJet").b>0.
                lace_frame=0
                blends=[(0.,),(.46,),(1.,),(lace_default,)]
            elif blend_review and shot in (1,2):
                # Keep the original clock for the next face. Only the
                # transient creek instance changes during this pause.
                film,=[c.get_material(0) for c in island.get_components_by_class(u.ProceduralMeshComponent)
                       if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
                       and c.get_material(0).get_editor_property("parent")==island.get_editor_property("creek_material")]
                settings=("OutletGradeBlend","OutletGlossBlend")
                a,b=(film.get_scalar_parameter_value(k) for k in settings)
                assert 0.<a<=1. and 0.<b<=1. and film.get_vector_parameter_value("RiverJet").b>0.
                blends=[(0.,0.),(a,0.),(0.,b),(a,b)]
                if shot==2 and "-OutletRainGrade" in args:
                    blends=[(a,b),(.75,b),(.60,b),(a,b)]
            else:
                send("Shot")
                stage=94
                return
            assert gs.set_game_paused(world,True)
            freeze=now
            settle=time.monotonic()
            stage=95
            return
        elif stage==97 and now-freeze>=.17:
            # Sample the advancing breaker without moving the next weather
            # transition. Each pair ends with the authored parameter restored.
            lace_frame+=1
            assert film.get_scalar_parameter_value(settings[0])==lace_default
            assert island.water_at(mouth,now).valid and gs.set_game_paused(world,True)
            freeze=now
            blends=[(0.,),(lace_default,)]
            settle=time.monotonic()
            stage=95
        elif stage in (95,96) and time.monotonic()-settle>.65:
            assert gs.is_game_paused(world) and abs(now-freeze)<.001
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
            if not blends:
                assert gs.set_game_paused(world,False)
                stage=97 if lace_review and lace_frame<3 else 94
                return
            if stage==95:
                for k,value in zip(settings,blends[0]):
                    film.set_scalar_parameter_value(k,value)
                stage=96
            else:
                values=blends.pop(0)
                assert all(abs(film.get_scalar_parameter_value(k)-value)<.001
                           for k,value in zip(settings,values))
                if lace_review:
                    u.log(f"GENESIS_TIDAL_LACE face={shot} t={now:.4f} breakup={values[0]:.3f}")
                else:
                    a,b=values
                    u.log(f"GENESIS_TIDAL_BLEND face={shot} t={now:.4f} grade={a:.3f} gloss={b:.3f}")
                send("Shot")
                stage=95
            settle=time.monotonic()
        elif stage==94 and t>10.8:
            shot+=1
            if shot==5:
                if spray_review:
                    assert spray_frame==24
                u.log("GENESIS_TIDAL_FACES PASS")
                finish()
            else:
                assert island.select_face(shot)
                start=now
                stage=90
        elif stage==71:
            if not views:
                u.log("GENESIS_DRAINAGE PASS transition")
                finish()
                return
            k,high=views.pop(0)
            _,a,b=anchor[k]
            aim=(a+b)*.5
            delta=anchor[k+5][2]-a
            along=u.Vector(delta.x,delta.y,0.)/math.hypot(delta.x,delta.y)
            side=u.Vector(-along.y,along.x,0.)
            stand(aim-side*720.)
            if high:
                eye=aim+u.Vector(-25.,0.,3500.)
            else:
                if river_film:
                    # Keep the near bank and the moving surface in view.
                    # The wider bank camera passed through a spruce.
                    eye=aim+side*115.-along*165.
                    eye.z=max(aim.z,island.sample_environment(eye).floor_z)+148.
                    aim+=along*110.
                else:
                    eye=aim+side*325.-along*420.
                    eye.z=island.sample_environment(eye).floor_z+163.
                    aim+=along*240.
            lens=pawn.get_component_by_class(u.CameraComponent)
            lens.set_absolute(True,True,False)
            lens.set_world_location_and_rotation(eye,u.MathLibrary.find_look_at_rotation(eye,aim),False,True)
            u.log(f"GENESIS_DRAINAGE view={k} high={int(high)} eye={eye} aim={aim}")
            start=now
            river_frame=0
            stage=72
        elif stage==72 and river_film and t>1. and now>9.:
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
            send("Shot")
            river_frame+=1
            if river_frame==60:
                start=now
                stage=73
        elif stage==72 and not river_film and t>2.25:
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
            send("Shot")
            stage=73
        elif stage==73 and t>(.25 if river_film else 2.75):
            stage=71
        elif stage==41 and pullback:
            if not footfalls:
                u.log("GENESIS_PULLBACK PASS")
                finish()
                return
            case,target,heading=footfalls.pop(0)
            along=u.Vector(math.cos(math.radians(heading)),math.sin(math.radians(heading)),0.)
            water=island.water_at(target,now)
            assert water.valid and water.is_creek
            flow=water.particle_velocity
            speed=flow.x*along.x+flow.y*along.y
            assert speed<0. if case=="return" else speed>0.
            aim=u.Vector(target.x,target.y,water.surface_z)
            # Keep the character outside the shot and hold the same world
            # space centre while fine close-up foam fades into wider flecks.
            stand(target-along*410.)
            ray=u.Vector(-along.y,along.x,0.)*.52-along*.68+u.Vector(0.,0.,1.)
            if overhead:
                # Same camera distance. Retain a small planar component so
                # looking down the axis does not produce an ambiguous yaw.
                ray=(u.Vector(0.,0.,1.)-along*.035)*(ray.length()/math.hypot(1.,.035))
            eye=aim+ray*(239.4 if creek_faces else 85.)
            lens=pawn.get_component_by_class(u.CameraComponent)
            lens.set_absolute(True,True,False)
            lens.set_world_location_and_rotation(eye,u.MathLibrary.find_look_at_rotation(eye,aim),False,True)
            u.log(f"GENESIS_PULLBACK case={case} along_cm_s={speed:.3f} aim={aim}")
            start=now
            shot=0
            stage=51
            if creek_faces:
                night_left=night_frames-1
                if night_start:
                    shot=4
                elif rain_profile:
                    shot=3
                assert island.select_face(shot)
                stage=52
        # Sea state settles last, at 1.8 times the 4 s climate duration.
        elif stage==52 and t>8.:
            camera=gs.get_player_camera_manager(world,0)
            assert (camera.get_camera_location()-eye).length()<1.
            target=island.get_editor_property("faces")[shot]
            climate=island.climate_at(now)
            for key in ("wind","swell","fog","light","moon","rain"):
                assert abs(climate.get_editor_property(key)-target.get_editor_property(key))<.001,key
            rain=film.get_scalar_parameter_value("RainIntensity")
            runoff=film.get_scalar_parameter_value("Runoff")
            # Ripple intensity follows the moving shower at the camera.
            # The settled weather profile above controls the island envelope.
            local_rain=island.rain_at(camera.get_camera_location(),now)
            assert (local_rain>0.)==(shot in (2,3))
            assert abs(rain-local_rain)<.01,(rain,local_rain)
            assert abs(runoff-island.ground_wetness(now))<.01
            assert island.water_at(aim,now).is_creek
            u.log(f"GENESIS_CREEK_FACE slot={shot} title={target.get_editor_property('title')} rain={rain:.3f} runoff={runoff:.3f}")
            if rain_profile:
                rain_samples=[rain]
                send("CsvProfile START")
                start=now
                stage=54
                return
            rain_frame=1
            send("Shot")
            stage=53
        elif stage==53 and rain_sequence and shot in (2,3) and rain_frame<=5:
            # Same half-second of the settled shower in both material runs.
            if t>=8.+.1*rain_frame:
                assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
                u.log(f"GENESIS_IMPACT slot={shot} sample={rain_frame} time={t:.4f}")
                send("Shot")
                rain_frame+=1
        elif stage==53 and shot==4 and night_left>0:
            # Give a single frame a camera cut while keeping the pose fixed.
            # The probe is restricted to this disposable unattended editor.
            if night_cut and night_left in (3,2):
                cut=int(night_left==3)
                send(f"r.Test.CameraCut {cut}")
                assert u.SystemLibrary.get_console_variable_int_value("r.Test.CameraCut")==cut
                u.log(f"GENESIS_MOON_CUT enabled={cut}")
            u.log(f"GENESIS_MOON followup={night_frames-night_left} time={t:.4f}")
            send("Shot")
            night_left-=1
        elif stage==53 and t>8.65:
            shot+=1
            if shot==5:
                u.log("GENESIS_CREEK_FACES PASS")
                finish()
                return
            assert island.select_face(shot)
            start=now
            stage=52
        elif stage==54:
            # The storm front moves through the fixed view. Record its
            # actual strength so two runs can be checked before comparison.
            if t<12.:
                if t>=len(rain_samples)*.5:
                    rain_samples.append(film.get_scalar_parameter_value("RainIntensity"))
                return
            send("CsvProfile STOP")
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
            assert len(rain_samples)==24 and min(rain_samples)>0.
            u.log("GENESIS_RAIN_SERIES "+",".join(f"{sample:.4f}" for sample in rain_samples))
            assert island.water_at(aim,now).is_creek
            start=now
            stage=55
        elif stage==55 and t>1.:
            u.log(f"GENESIS_RAIN_PROFILE PASS material={expected_water}")
            finish()
        elif stage==51:
            if t<1.:
                return
            camera=gs.get_player_camera_manager(world,0)
            assert (camera.get_camera_location()-eye).length()<1.
            if shot<18 and t>=1.1+shot*.16:
                u.log(f"GENESIS_PULLBACK case={case} shot={shot} height_cm={eye.z-aim.z:.2f} t={now:.4f}")
                send("Shot")
                shot+=1
            if t>4.3:
                assert shot==18
                stage=41
                return
            alpha=min(1.,(t-1.)/2.9)
            eye=aim+ray*(85.*(9.**alpha))
            lens=pawn.get_component_by_class(u.CameraComponent)
            lens.set_world_location_and_rotation(eye,u.MathLibrary.find_look_at_rotation(eye,aim),False,True)
        elif stage==41:
            if not footfalls:
                if timing:
                    send("CsvProfile STOP")
                    stage=45
                    start=now
                else:
                    u.log("GENESIS_WAKE PASS motion route")
                    finish()
                return
            case,target,heading=footfalls.pop(0)
            if step_review and case=="return":
                heading=0.
            rad=math.radians(heading)
            approach=target-u.Vector(math.cos(rad),math.sin(rad),0.)*12.
            if step_review and case=="return":
                approach=target-return_stride
            stand(approach)
            look(heading,-42.)
            if side_view or step_review:
                # Hold the lens still in PIE. Choose the lit bank without
                # changing the walker heading.
                sun=gs.get_actor_of_class(world,u.DirectionalLight)
                ray=sun.get_actor_forward_vector()
                across=u.Vector(-math.sin(rad),math.cos(rad),0.)
                sign=1. if ray.x*across.x+ray.y*across.y>=0. else -1.
                aim=u.Vector(target.x,target.y,island.water_at(target,now).surface_z)
                eye=aim-across*(sign*118.)+u.Vector(0.,0.,58. if step_review else 139.)
                lens=pawn.get_component_by_class(u.CameraComponent)
                lens.set_absolute(True,True,False)
                lens.set_world_location_and_rotation(eye,u.MathLibrary.find_look_at_rotation(eye,aim),False,True)
                u.log(f"GENESIS_WAKE side eye={eye} aim={aim} downstream_screen={-sign}")
            start=now
            stage=42
        elif stage==42 and t>2.:
            assert pawn.character_movement.is_moving_on_ground()
            anchor=pawn.get_actor_location()
            w=island.water_at(anchor,now)
            assert w.valid and w.is_creek
            u.log(f"GENESIS_WAKE case={case} depth={w.mean_depth:.2f} velocity={w.particle_velocity}")
            send("Input.+key W")
            start=now
            shot=0
            stage=43
        elif stage==43 and step_burst and t<.18:
            camera=gs.get_player_camera_manager(world,0)
            assert (camera.get_camera_location()-eye).length()<1.
            impact,key=max((stream.get_vector_parameter_value("Wake"+k).b,k) for k in "ABCD")
            # Read the material every frame. A strike can occur between shots.
            if impact>=start-.001:
                origin=stream.get_vector_parameter_value("Wake"+key)
                wake=u.Vector(100.*origin.r,100.*origin.g,0.)
                mesh=pawn.mesh
                nearest=math.inf
                for bone in ("ball_l","ball_r"):
                    toe=mesh.get_socket_location(bone)
                    delta=math.hypot(toe.x-wake.x,toe.y-wake.y)
                    nearest=min(nearest,delta)
                    u.log(f"GENESIS_STEP_POSE case={case} age={now-impact:.4f} bone={bone} distance_cm={delta:.3f} toe={toe}")
                if abs(now-impact)<.001:
                    u.log(f"GENESIS_STEP_ONSET case={case} nearest_cm={nearest:.4f}")
                    assert nearest<.25,(case,nearest)
            if shot<4 and t>=(.05,.083,.116,.15)[shot]:
                u.log(f"GENESIS_STEP_BURST case={case} frame={shot} t={t:.4f} age={now-impact:.4f}")
                send("Shot")
                shot+=1
        elif stage==43 and t>=.18:
            send("Input.-key W")
            if step_burst:
                assert shot==4
                shot=0
            stage=44
            if side_view or step_review:
                # Read the actual material write, independent of the delay
                # between pressing W and the first moving contact.
                stamp,contact=max((stream.get_vector_parameter_value("Wake"+key).b,"Wake"+key)
                                  for key in "ABCD")
                assert start-.01<=stamp<=now+.01,(start,stamp,now)
                origin=stream.get_vector_parameter_value(contact)
                p=u.Vector(100.*origin.r,100.*origin.g,0.)
                sample=island.water_at(p,stamp)
                current=sample.particle_velocity
                camera=gs.get_player_camera_manager(world,0)
                u.log(f"GENESIS_WAKE {contact} at={p} current={current} fov={camera.get_fov_angle()}")
                if step_review:
                    assert sample.valid and sample.is_creek
                    assert math.hypot(anchor.x-p.x,anchor.y-p.y)<140.
                    if case=="return":
                        signed=current.x*eddy_axis.x+current.y*eddy_axis.y
                        u.log(f"GENESIS_WAKE toe_return_cm_s={signed:.3f} at_s={stamp:.4f}")
                        assert signed < -5.,signed
                else:
                    delay=(.25,.50,.75)[2-len(footfalls)]
                    stage=46
        elif stage==46 and now-stamp>=delay:
            assert now-stamp<delay+.06
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
            assert gs.set_game_paused(world,True)
            settle=time.monotonic()
            stage=47
        elif stage in (47,48,49,50) and time.monotonic()-settle>.65:
            # One age per replay. At the same frozen instant, remove only
            # this ring on the transient material for a matching control.
            assert gs.is_game_paused(world) and abs(now-stamp-delay)<.06
            if stage==48:
                stream.set_vector_parameter_value(contact,u.LinearColor(0.,0.,-10.,1.))
                stage=49
                settle=time.monotonic()
                return
            if stage==50:
                assert gs.set_game_paused(world,False)
                stage=41
                return
            u.log(f"GENESIS_WAKE {contact} age={now-stamp:.3f} control={int(stage==49)}")
            send("Shot")
            stage+=1
            settle=time.monotonic()
        elif stage==44 and shot<4 and t>=((.18,.25,.35,.50) if step_review else (.23,.39,.59,.86))[shot]:
            assert (pawn.get_actor_location()-anchor).length()>2.
            u.log(f"GENESIS_WAKE case={case} sample={shot} step_s={t:.3f}")
            if not timing:
                send("Shot")
            shot+=1
        elif stage==44 and shot==4 and t>1.55:
            stage=41
        elif stage==45 and t>1.:
            u.log("GENESIS_WAKE PASS timing route")
            finish()
        elif stage==61 and t>8.:
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-eye).length()<1.
            w=island.water_at(mid,now)
            assert w.valid and w.is_creek
            if shot==0:
                dry_depth=w.mean_depth
            else:
                assert w.mean_depth>dry_depth
            u.log(f"GENESIS_BAR view={shelf_view} shot={shot} eye={eye} aim={aim} depth_cm={w.mean_depth:.3f}")
            send("Shot")
            stage=62
        elif stage==62 and t>8.65:
            if shot==1:
                u.log("GENESIS_BAR PASS")
                finish()
                return
            assert island.select_face(3)
            start=now
            shot=1
            stage=61
        elif stage==21:
            if not views:
                u.log("GENESIS_BANK PASS")
                finish()
                return
            _,a,b=views.pop(0)
            mid=(a+b)*.5
            yaw=math.degrees(math.atan2(b.y-a.y,b.x-a.x))
            stand(mid)
            look(yaw,-30.)
            start=now
            stage=22
        elif stage==22 and t>2.:
            send("Shot")
            stage=23
        elif stage==23 and t>2.6:
            look(yaw+155.,-30.)
            stage=24
        elif stage==24 and t>3.8:
            send("Shot")
            stage=25
        elif stage==25 and t>4.6:
            stage=21
        elif stage==1 and t>2.:
            assert pawn.character_movement.is_moving_on_ground()
            send("Shot")
            stage=2
        elif stage==2 and t>2.7:
            stand(mid)
            look(yaw,-26.)
            stage=3
        elif stage==3 and t>4.4:
            here=pawn.get_actor_location()
            assert island.sample_environment(here).water.is_creek
            assert pawn.character_movement.is_moving_on_ground()
            dry_depth=island.sample_environment(mid).water.mean_depth
            pc.save_waymark()
            assert not pc.local_walk_state().journey_succeeded
            send("Shot")
            stage=4
        elif stage==4 and t>5.2:
            send("Input.+key W")
            stage=5
        elif stage==5 and t>5.55:
            send("Input.-key W")
            send("Shot")
            stage=6
        elif stage==6 and t>6.3:
            send("Input.+key V")
            stage=7
        elif stage==7 and t>6.45:
            send("Input.-key V")
            look(yaw,-44.)
            stage=8
        elif stage==8 and t>7.8:
            if "-WashedReview" in args:
                check_shingle(0.)
            send("Shot")
            if "-OutletReview" in args:
                capture=now
                anchor=gs.get_player_camera_manager(world,0).get_camera_location()
                stage=31
            else:
                stage=9
        elif stage in (31,32) and now-capture>=(stage-30)*.5/.71:
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-anchor).length()<1.
            u.log(f"GENESIS_OUTLET dry_dt={now-capture:.4f}")
            send("Shot")
            stage=32 if stage==31 else 9
        elif stage==9 and t>9.:
            assert pawn.character_movement.is_moving_on_ground()
            send("Input.+key R")
            stage=10
        elif stage==10 and t>9.15:
            send("Input.-key R")
            stage=11
        elif stage==11 and t>20.:
            wet=island.ground_wetness(now)
            current=island.water_at(mid,now)
            assert wet>.03 and current.is_creek
            assert abs(current.mean_depth-dry_depth-3.*wet)<.08
            if "-FluxAudit" in args and "-OutletSaved" in args:
                film,=[c.get_material(0) for c in island.get_components_by_class(u.ProceduralMeshComponent)
                       if isinstance(c.get_material(0),u.MaterialInstanceDynamic)
                       and c.get_material(0).get_editor_property("parent")==island.get_editor_property("creek_material")]
                material_wet=film.get_scalar_parameter_value("Runoff")
                ocean_rate=tide.get_vector_parameter_value("RiverJet").b
                assert abs(film.get_vector_parameter_value("RiverJet").b-ocean_rate)<.00001
                assert abs(material_wet-wet)<.01
                assert abs(ocean_rate/dry_jet-(1.+.2*material_wet)*(1.+.125*material_wet))<.0001
                assert check_flux(island,now)<check_flux(island,now+180.)
            if "-WashedReview" in args:
                check_shingle(wet)
            send("Shot")
            u.log(f"GENESIS_RILL runoff={wet:.3f} dry_cm={dry_depth:.2f} rain_cm={current.mean_depth:.2f}")
            if "-OutletReview" in args:
                capture=now
                stage=33
            else:
                stage=12
        elif stage in (33,34) and now-capture>=(stage-32)*.5/.71:
            u.log(f"GENESIS_OUTLET rain_dt={now-capture:.4f}")
            send("Shot")
            stage=34 if stage==33 else 35
        elif stage==35 and now-capture>2.2:
            # Move 3 m inland and watch the joining water in both wave phases.
            direction=u.Vector(math.cos(math.radians(end_yaw)),math.sin(math.radians(end_yaw)),0.)
            stand(mouth-direction*310.)
            look(end_yaw,-25.)
            stage=36
        elif stage in (36,37,38) and now-capture>4.+(stage-36)*2.1:
            if compare_jet:
                # Control only the ocean's response, leaving the flowing river,
                # the bed and the local weather unchanged in this PIE world.
                tide=next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                          if c.get_name()=="Tide").get_material(0)
                assert isinstance(tide,u.MaterialInstanceDynamic)
                jet=tide.get_vector_parameter_value("RiverJet")
                assert jet.b>0. and abs(math.hypot(jet.r,jet.g)-1.)<.001
                assert gs.set_game_paused(world,True)
                freeze=now
                phase=stage
                anchor=gs.get_player_camera_manager(world,0).get_camera_location()
                settle=time.monotonic()
                stage=80
                return
            send("Shot")
            stage+=1
        elif stage in (80,81,82,83,84) and time.monotonic()-settle>.65:
            assert gs.is_game_paused(world) and abs(now-freeze)<.001
            assert (gs.get_player_camera_manager(world,0).get_camera_location()-anchor).length()<1.
            if stage==81:
                tide.set_vector_parameter_value("RiverJet",u.LinearColor(jet.r,jet.g,0.,jet.a))
            elif stage==83:
                tide.set_vector_parameter_value("RiverJet",jet)
            elif stage==84:
                assert abs(tide.get_vector_parameter_value("RiverJet").b-jet.b)<1.e-5
                assert gs.set_game_paused(world,False)
                stage=phase+1
                return
            else:
                rate=tide.get_vector_parameter_value("RiverJet").b
                assert abs(rate-(jet.b if stage==80 else 0.))<1.e-5
                u.log(f"GENESIS_JET_PAIR phase={phase} time={now:.4f} ocean_rate={rate:.5f}")
                send("Shot")
            settle=time.monotonic()
            stage+=1
        elif stage==39 and now-capture>9.:
            if "-FluxAudit" in args and "-OutletSaved" in args:
                # Evaluate the trailing hydrograph without skipping the
                # simulation clock. No further images use this PIE weather.
                assert island.set_rain_intensity(0.)
                assert .05<check_flux(island,now+55.)<island.ground_wetness(now)
                assert check_flux(island,now+360.)<.001
            u.log("GENESIS_OUTLET PASS")
            stage=12
        elif stage==12 and t>21.:
            u.log("GENESIS_RILL PASS banks wet_save first third runoff")
            finish()
    except Exception:
        u.log_error(traceback.format_exc())
        u.log("GENESIS_RILL FAIL")
        finish()

level.editor_request_begin_play()
token=u.register_slate_post_tick_callback(tick)
