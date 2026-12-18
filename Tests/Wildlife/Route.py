"""Disposable Windward PIE. Local camera inspection, no shared map or user profile edits."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

args = u.SystemLibrary.get_command_line()
assert all(flag in args for flag in ("-unattended", "-RenderOffscreen", "-WildsAudit",
                                     "-LivingWilds", "-WaymarkTest", "-WildsRoute"))
pair = "-WildsPair" in args
film = "-WildsFilm" in args
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
v = u.Vector
limit = time.monotonic()+(155. if "-WildsPause" in args or "-WildsCoastFilm" in args else 125.)
ended = False
routine = None
frame = 0


def finish():
    global ended, limit
    ended = True
    limit = time.monotonic()+10.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def wait(count):
    for _ in range(count):
        yield


def dual(host, client, groups, peer):
    # Shared world and animal identities plus current alarm state, not camera state.
    pawn = gs.get_player_character(client, 0)
    island = gs.get_actor_of_class(host, u.Island)
    assert pawn and island
    yield from wait(45)
    assert groups.review_census() >= 0 and groups.review_census() == peer.review_census()
    for k in range(6):
        a, b = groups.review_sites(k), peer.review_sites(k)
        assert len(a) == len(b) and all((p-q).length()<.1 for p,q in zip(a,b))
    start = groups.review_census()
    host_pawn = gs.get_player_character(host,0)
    original = host_pawn.get_actor_location()
    goal = min((p for p in groups.review_sites(4) if (p-original).length()>600.),
               key=lambda p:(p-original).length())
    u.log("WILDS_PEER approach kind=4")
    host_pawn.set_actor_location(goal+v(0,0,112), False, True)
    facing = u.MathLibrary.find_look_at_rotation(goal,pawn.get_actor_location())
    pawn.get_controller().set_control_rotation(u.Rotator(roll=0.,pitch=4.,yaw=facing.yaw))
    yield from wait(51)
    camera = gs.get_player_camera_manager(client,0)
    toward = u.MathLibrary.find_look_at_rotation(camera.get_camera_location(),goal)
    assert abs((camera.get_camera_rotation().yaw-toward.yaw+180.)%360.-180.)>100., "peer facing the patch"
    assert groups.review_census() != start
    assert groups.review_census() == peer.review_census()
    alarm = groups.review_census()
    u.log("WILDS_PEER release kind=4")
    host_pawn.set_actor_location(original, False, True)
    yield from wait(52)
    assert alarm != groups.review_census() == peer.review_census()
    if "-WildsVisitor" in args:
        # Move the second player's authority pawn. The host stays at the
        # clearing and the peer's camera never drives the shared response.
        guest=gs.get_player_character(host,1)
        assert guest and guest!=host_pawn
        guest_origin=guest.get_actor_location()
        meadow=min(groups.review_sites(5),key=lambda s:(s-original).length())
        def move(q):
            guest.set_actor_location(v(q.x,q.y,island.sample_environment(q).floor_z+113.),False,True)
        def rabbit():
            meshes=[m for m in groups.get_components_by_class(u.ProceduralMeshComponent)
                    if m.is_visible() and "Brush rabbit" in map(str,m.get_editor_property("component_tags"))]
            return min(meshes,key=lambda m:(m.get_world_location()-meadow).length()).get_world_location()
        def verify(label):
            assert groups.review_census()==peer.review_census(),label
            assert (host_pawn.get_actor_location()-original).length()<100.
            u.log(f"WILDS_VISITOR {label} site={meadow} guest={guest.get_actor_location()} body={rabbit()}")
        yield from wait(119)
        verify("before")
        u.log("WILDS_VISITOR walk")
        move(meadow+v(-185,0,0))
        yield from wait(45)
        verify("flight")
        landing=rabbit()
        assert (landing-meadow).length()>295.
        guest.set_actor_location(guest_origin,False,True)
        yield from wait(129)
        verify("return")
        assert (rabbit()-meadow).length()<30.
        u.log("WILDS_VISITOR block")
        move(landing)
        yield from wait(45)
        verify("held")
        assert (rabbit()-meadow).length()<30.
        guest.set_actor_location(guest_origin,False,True)
        yield from wait(128)
        verify("away")
        u.log("WILDS_VISITOR PASS remote approach, retreat and hold agreed")
    u.log("WILDS_PAIR PASS group locations, member and world digest, approach and release with peer looking away")


def walk(world, pawn, wild):
    land = gs.get_actor_of_class(world,u.Island)
    pc = pawn.get_controller()
    sites = [sorted(wild.review_sites(k), key=lambda p:(p-land.get_actor_location()).length()) for k in range(6)]
    u.log("WILDS_ROUTE groups="+str(list(map(len,sites))))
    cam = pawn.get_component_by_class(u.CameraComponent)
    mgr = gs.get_player_camera_manager(world,0)
    origin = pawn.get_actor_location()
    pc.toggle_clean_view()
    land.set_editor_property("transition_seconds",2.)
    assert land.select_face(0)

    def send(text):
        u.SystemLibrary.execute_console_command(world,text,pc)

    def elapsed(seconds):
        until = gs.get_time_seconds(world)+seconds
        while gs.get_time_seconds(world)<until:
            yield

    target = None
    run = f"Wilds{int(time.time())}"
    u.log("WILDS_CLIP prefix="+run)

    def shot(label):
        eye = mgr.get_camera_location()
        angle, lens = mgr.get_camera_rotation(), mgr.get_fov_angle()
        sample = land.sample_environment(eye)
        u.log(f"WILDS_SHOT {label} frame={frame} t={gs.get_time_seconds(world):.3f} rain={sample.rain:.4f} sun={sample.climate.elevation:.2f} fov={lens:.2f} eye={eye} rotation={angle}")
        if target:
            location, rotation, requested = target
            error = max(abs((getattr(angle,k)-getattr(rotation,k)+180.)%360.-180.) for k in ("pitch","yaw","roll"))
            if (eye-location).length()>3. or abs(requested-lens)>.2 or error>.25:
                u.log_warning(f"WILDS_LENS displaced {label} requested={requested} degreesOff={error:.2f}")
        send(f"Shot filename={run}-{label}-{frame:04d}.png -nosuffix")

    def see(eye, aim, fov, lock=True):
        nonlocal target
        target = (eye,u.MathLibrary.find_look_at_rotation(eye,aim),fov)
        cam.set_editor_property("use_pawn_control_rotation",False)
        cam.set_absolute(True,True,False)
        if lock:
            send(f"FOV {fov}")
        cam.set_field_of_view(float(fov))
        cam.set_world_location_and_rotation(eye,target[1],False,True)

    def inspect(label, eye, aim, fov, count=1):
        see(eye,aim,fov)
        yield from wait(12)
        if label=="thrush":
            bird=bounds(p)
            u.log(f"WILDS_PERCH occupied={int(bool(bird and (bird[0]-p).length()<17.))}")
        for _ in range(count):
            shot(label)
            yield

    def patch(p):
        # The school's centroid moves independently from its surveyed
        # feeding site. Match its original site in the editor audit tags.
        kind=next(i for i,group in enumerate(sites) if any((p-q).length()<.1 for q in group))
        tag=("Silver gull","Varied thrush","Copper butterfly","Lantern beetle","Stream trout","Brush rabbit")[kind]
        if kind==4:
            import math
            site=f"Pool_{math.floor(p.x+.5)}_{math.floor(p.y+.5)}"
            matches=[m for m in wild.get_components_by_class(u.ProceduralMeshComponent)
                     if m.is_visible() and site in map(str,m.get_editor_property("component_tags"))]
            assert len(matches)<=1
            return matches[0] if matches else None
        limit=(4850.,1000.,600.,600.,700.,350.)[kind]
        candidates=[mesh for mesh in wild.get_components_by_class(u.ProceduralMeshComponent)
                    if mesh.is_visible() and (mesh.get_world_location()-p).length()<limit and
                    tag in map(str,mesh.get_editor_property("component_tags"))]
        return min(candidates,key=lambda mesh:(mesh.get_world_location()-p).length(),default=None)

    def bounds(p):
        mesh=patch(p)
        return u.SystemLibrary.get_component_bounds(mesh) if mesh else None

    def contact(label,p,fish):
        # Sample the submitted section, not the analytic center. Test both
        # vertical extremes plus head, tail and lateral extrema of each body.
        mesh=patch(p)
        if not mesh:
            u.log_warning("WILDS_CONTACT missing "+label)
            return
        origin=mesh.get_world_location()
        verts=list(u.ProceduralMeshLibrary.get_section_from_procedural_mesh(mesh,0)[0])
        members=3 if fish else 1
        assert len(verts)>0 and len(verts)%members==0
        count=len(verts)//members
        clear=[]
        immersed=[]
        centers=[]
        for i in range(members):
            points=verts[count*i:count*(i+1)]
            high=max(q.z for q in points)
            low=min(q.z for q in points)
            centers.append(origin.z-p.z+.5*(high+low))
            for axis in ("x","y","z"):
                for bound in (min,max):
                    q=origin+bound(points,key=lambda pt:getattr(pt,axis))
                    sample=land.sample_environment(q)
                    clear.append(q.z-sample.floor_z)
                    if fish:
                        immersed.append(sample.water.surface_z-q.z if sample.water.valid and sample.water.is_creek else -999.)
        u.log(f"WILDS_CONTACT {label} n={len(clear)} floor={min(clear):.3f} "
              f"immersed={min(immersed,default=0.):.3f} meanZ={sum(centers)/members:.3f} site={p}")

    def stand(p):
        z = land.sample_environment(p).floor_z
        pawn.set_actor_location(v(p.x,p.y,z+113.),False,True)

    def compare(label):
        # Toggle only this actor's presentation for a local plate. The same
        # camera remains fixed. World time and vegetation keep moving.
        eye = mgr.get_camera_location()
        before = wild.review_census()
        wild.set_actor_hidden_in_game(True)
        yield from wait(7)
        shot(label+"-hidden")
        yield from wait(2)
        wild.set_actor_hidden_in_game(False)
        yield from wait(7)
        assert (eye-mgr.get_camera_location()).length()<2.
        assert before == wild.review_census(), "membership or alert changed during plate"
        shot(label+"-visible")
        yield

    record = "-DeterministicAudio" in args
    if record:
        u.AudioMixerLibrary.start_recording_output(world,72.)
    yield from wait(52)
    if "-WildsCoastFilm" in args:
        # Keep a shore horizon for judging the turn direction. The player,
        # the three original survey sites and all flight clocks stay live.
        assert sites[0] and film
        cove=min(sites[0],key=lambda q:abs(q.y))
        eye=cove+v(-6850,0,-850)
        see(eye,cove+v(2300,0,0),94)
        yield from wait(20)
        for i in range(72*24):
            if i%4==0:
                shot("coast")
            yield
        if record:
            u.AudioMixerLibrary.stop_recording_output(world,u.AudioRecordingExportType.WAV_FILE,run,"")
        u.log("WILDS_COAST done")
        return
    if "-WildsReachFilm" in args:
        # A fixed review camera, watching real fish without guiding them.
        # The observer remains on the bank. Record six mesh extrema per
        # fish as well as the ordinary centre and fin clearance audit.
        assert film and sites[4]
        p=sites[4][0]
        stand(p+v(0,-530,0))
        see(p+v(70,-345,504),p+v(0,0,17),83)
        yield from wait(32)
        tracked=patch(p)
        assert tracked
        for i in range(432):
            if i%4==0:
                assert patch(p)==tracked
                contact("reach",p,True)
            if i%2==0:
                shot("reach")
            yield
        if record:
            u.AudioMixerLibrary.stop_recording_output(world,u.AudioRecordingExportType.WAV_FILE,run,"")
        u.log("WILDS_REACH done")
        return
    shot("arrival")
    send("Input.+key W")
    yield from wait(25)
    send("Input.-key W")
    yield from wait(10)
    travel = (pawn.get_actor_location()-origin).length()
    u.log(f"WILDS_WALK cm={travel:.2f}")
    assert travel>100.
    shot("walk")
    yield from wait(5)
    if film and sites[4]:
        # Use the actual V and right-mouse walk lens first. Only relocate
        # the disposable pawn to the bank and turn it to face the shoal.
        p=sites[4][0]
        stand(p+v(0,-200,0))
        send("Input.+key V")
        yield from wait(3)
        send("Input.-key V")
        yield from wait(12)
        pc.set_control_rotation(u.MathLibrary.find_look_at_rotation(
            mgr.get_camera_location(),p+v(0,0,10)))
        yield from wait(10)
        shot("bank")
        send("Input.+key RightMouseButton")
        yield from wait(12)
        for _ in range(24):
            shot("inspect")
            yield
        send("Input.-key RightMouseButton")
        yield from wait(3)
        send("Input.+key V")
        yield from wait(3)
        send("Input.-key V")
        stand(origin)
        yield from wait(12)
    if sites[2]:
        p = sites[2][0]
        yield from inspect("copper", p+v(-188,60,101),p+v(0,0,66),59,8 if film else 2)
    if sites[5]:
        p = sites[5][0]
        stand(p+v(-1020,0,0))
        yield from elapsed(4.8)
        yield from inspect("rabbit",p+v(161,53,67),p+v(0,0,17),28,3)
        contact("rabbit",p,False)
        stand(p+v(-265,0,0))
        yield from inspect("rabbit-flight",p+v(493,0,172),p+v(61,133,27),49,7)
        stand(origin)
    if sites[1]:
        p = sites[1][0]
        see(p+v(-225,195,83),p,55)
        yield from wait(6)
        # Use a currently occupied perch. During flight the patch origin
        # remains stationary but its mesh bounds move with the animal.
        for site in sites[1]:
            b=bounds(site)
            if b and (b[0]-site).length()<17.:
                p=site
                break
        yield from inspect("thrush",p+v(-84,145,45),p+v(0,0,9),24,4)
    if sites[4]:
        p = sites[4][0]
        eye, aim = p+v(-32,44,138),p+v(0,0,10)
        stand(p+v(380,0,0))
        yield from inspect("pool-before",eye,aim,45,5)
        contact("before",p,True)
        if film:
            yield from compare("pool")
        u.log("WILDS_FISH approach")
        stand(p+v(0,-172,0))
        yield from wait(7)
        for _ in range(15 if film else 3):
            shot("pool-approach")
            yield
        contact("approach",p,True)
        see(eye,eye+v(-300,20,0),70)
        u.log("WILDS_FISH release")
        stand(p+v(420,0,0))
        yield from elapsed(4.9)
        yield from inspect("pool-return",eye,aim,45,5)
        contact("return",p,True)
        assert land.select_face(2)
        yield from elapsed(2.35)
        contact("rain",p,True)
        shot("pool-rain")
        yield from wait(3)
        assert land.select_face(4)
        yield from elapsed(2.5)
        contact("moon",p,True)
        shot("pool-night")
        yield from wait(3)
    if sites[3]:
        if not sites[4]:
            assert land.select_face(4)
            yield from elapsed(2.5)
        p = sites[3][0]
        yield from inspect("lantern",p+v(-246,-133,99),p+v(0,0,86),60,8 if film else 3)
    assert land.select_face(1)
    yield from elapsed(2.35)
    if sites[0]:
        p = sites[0][0]
        see(p+v(-4350,0,-855),p,62)
        yield from wait(8)
        flock=bounds(p)
        center=flock[0] if flock else p
        # Lock to a fixed location looking over the water. Allow room for
        # two seconds of real flight without steering the walking camera.
        # Match LW01's fixed reference camera whenever this specific review
        # site exists. Keep the lookup isolated from normal travel and saves.
        same=(p-v(12700,8000,1310)).length()<.1
        if same:
            center=v(13815.807666,5255.942954,1519.909288)
        eye=center+v(-4100,0,-695)
        yield from inspect("gull",eye,center,64,48 if film else 6)
        if film:
            b=bounds(p)
            assert b, "missing cove group at detail stop"
            center=v(14607.145888,6919.837156,1402.434631) if same else b[0]
            eye=center+v(-2500,0,-338)
            yield from inspect("gull-detail",eye,center,46,2)
            yield from compare("gull")
            # A separate travelling camera for feather inspection. Follow the
            # shared component transform. Neither the pawn nor the bird moves
            # because of this lens. Keep listening through one full call cycle.
            wing=patch(p)
            assert wing, "missing group for flight inspection"
            for i in range(80):
                center=wing.get_world_location()
                see(center+v(1230,-670,-310),center,50,i==0)
                yield
                if i>=8:
                    shot("soar")
            yield
            see(p+v(950,-1250,-455),p,75)
            yield from elapsed(24.)
    if record:
        u.AudioMixerLibrary.stop_recording_output(world,u.AudioRecordingExportType.WAV_FILE,
                                                   run,"")
    yield from wait(12)
    assert all(sites), "one or more target habitats absent"
    u.log("WILDS_ROUTE PASS walk, diagnostics and camera stops. Inspect captures separately.")


def wait_in_meadow(world,pawn,wild,meadow,send):
    """Use walking controls with a single scripted look toward cover at the stop."""
    def distance():
        d=pawn.get_actor_location()-meadow
        return (d.x*d.x+d.y*d.y)**.5

    body=min((c for c in wild.get_components_by_class(u.ProceduralMeshComponent)
              if c.is_visible() and "Brush rabbit" in map(str,c.get_editor_property("component_tags"))),
             key=lambda c:(c.get_world_location()-meadow).length(),default=None)
    assert body and (body.get_world_location()-meadow).length()<30., "rabbit not home"
    camera=gs.get_player_camera_manager(world,0)
    pc=pawn.get_controller()
    def offset():
        assert body.is_visible(), "original rabbit left the view cache"
        d=body.get_world_location()-meadow
        return (d.x*d.x+d.y*d.y)**.5

    def bearing(point):
        return u.MathLibrary.find_look_at_rotation(camera.get_camera_location(),point)

    def frame(label,i):
        view=camera.get_camera_rotation()
        target=bearing(body.get_world_location())
        yaw=abs((view.yaw-target.yaw+180.)%360.-180.)
        pitch=abs(view.pitch-target.pitch)
        # Verify framing in addition to the site and displacement. The
        # unmodified captures remain the judge of actual grass occlusion.
        u.log(f"WILDS_FRAMING stage={label} i={i} yaw={yaw:.2f} pitch={pitch:.2f} fov={camera.get_fov_angle():.2f}")
        send(f"Shot filename={run}-{label}-{i:04d}.png -nosuffix")

    run=f"Watcher{int(time.time())}"
    u.log(f"WILDS_WATCH site={meadow} prefix={run}")
    send("Input.+key W")
    for _ in range(96):
        if distance()<567.:
            break
        yield
    send("Input.-key W")
    yield from wait(12)
    anchor=pawn.get_actor_location()
    drift=0.
    u.log(f"WILDS_STOP cm={distance():.2f} clock={gs.get_time_seconds(world):.3f}")
    # One look after stopping keeps the retreat and its origin in view.
    # Continue with the same first-person camera, lens and HUD.
    aim=(body.get_world_location()+meadow+v(0,0,14))*.5
    pc.set_control_rotation(bearing(aim))
    for i in range(276):
        drift=max(drift,(pawn.get_actor_location()-anchor).length())
        if i==23:
            u.log(f"WILDS_COVER cm={offset():.2f}")
            frame("cover",i)
        if i>=85:
            frame("return",i)
        yield
    u.log(f"WILDS_RESUME drift={drift:.3f} cm={offset():.2f} clock={gs.get_time_seconds(world):.3f}")
    send("Input.+key W")
    for i in range(276,312):
        if i==294:
            send("Input.-key W")
        frame("return",i)
        yield
    u.log(f"WILDS_AGAIN cm={offset():.2f} travel={(pawn.get_actor_location()-anchor).length():.2f}")


def approach(world, pawn, wild):
    """Move only the test walker, with its own camera facing away."""
    land=gs.get_actor_of_class(world,u.Island)
    pc=pawn.get_controller()
    base=land.get_actor_location()
    start=pawn.get_actor_location()
    # Same player inputs as the packaged meadow walk, before any pawn
    # placement or camera overrides. Leave the existing game weather alone.
    send=lambda text:u.SystemLibrary.execute_console_command(world,text,pc)
    meadow=min(wild.review_sites(5),key=lambda s:(s-start).length())
    walk_id=f"Stroll{int(time.time())}"
    u.log(f"WILDS_MEADOW prefix={walk_id} site={meadow}")
    send("Input.+key V")
    yield
    send("Input.-key V")
    yield from wait(39)
    send("Input.+key W")
    for i in range(144):
        if 24<=i<108:
            send(f"Shot filename={walk_id}-walk-{i:04d}.png -nosuffix")
        yield
    send("Input.-key W")
    yield from wait(10)
    u.log(f"WILDS_STROLL cm={(pawn.get_actor_location()-start).length():.2f}")
    if "-WildsPause" in args:
        pawn.set_actor_location(start,False,True)
        yield from wait(136)
        yield from wait_in_meadow(world,pawn,wild,meadow,send)
    pawn.set_actor_location(start,False,True)
    land.set_editor_property("transition_seconds",1.)
    assert land.select_face(0)
    yield from wait(132)

    def stand(q):
        sample=land.sample_environment(q)
        pawn.set_actor_location(v(q.x,q.y,sample.floor_z+113.),False,True)

    def face_away(q):
        yaw=u.MathLibrary.find_look_at_rotation(q,pawn.get_actor_location()).yaw
        pitch=-70. if k==0 else 5. if k==1 else 65.
        pc.set_control_rotation(u.Rotator(pitch=pitch,yaw=yaw,roll=0.))

    def tag(kind):
        return ("Silver gull","Varied thrush","Copper butterfly","Lantern beetle","Stream trout","Brush rabbit")[kind]

    def observed(kind,site):
        meshes=(m for m in wild.get_components_by_class(u.ProceduralMeshComponent)
                if m.is_visible() and tag(kind) in map(str,m.get_editor_property("component_tags")))
        return min(meshes,key=lambda m:(m.get_world_location()-site).length(),default=None)

    def check_pose(kind,site,stage):
        patch=observed(kind,site)
        if patch:
            p=patch.get_world_location()-site
            u.log(f"WILDS_BODY kind={kind} stage={stage} dz={p.z:.2f} dx={p.x:.2f} dy={p.y:.2f}")

    # Find dry beach under the coastal circuit, away from its empty centre.
    # A stationary walker remains there long enough for a real pass.
    beaches=[]
    for p in wild.review_sites(0):
        for x in range(20,41,2):
            for y in (0,8,-8,16,-16):
                q=p+v(-100*x,100*y,0)
                sample=land.sample_environment(q)
                if sample.valid and not sample.water.valid and base.z+95.<sample.floor_z<base.z+600.:
                    beaches.append((abs(x-24)+abs(y)*.22,p,q))
    for k in (0,1,2,4,5,3):
        if k==3:
            assert land.select_face(4)
            yield from wait(42)
        if k==0:
            if not beaches:
                u.log_warning("WILDS_ENCOUNTER no dry beach")
                continue
            _,p,q=min(beaches,key=lambda row:row[0])
        else:
            p=min((s for s in wild.review_sites(k) if (s-start).length()>1100.),
                  key=lambda s:(s-start).length())
            # Near-silent close approach. Never place the pawn on the perch.
            offset={1:156,2:37,3:20,4:135,5:195}[k]
            q=p+v(-offset,0,0)
        u.log(f"WILDS_BEGIN kind={k} site={p} target={q}")
        stand(q)
        face_away(p)
        yield from wait(6)
        toward=u.MathLibrary.find_look_at_rotation(pawn.get_actor_location(),p)
        separation=abs((pc.get_control_rotation().yaw-toward.yaw+180.)%360.-180.)
        u.log(f"WILDS_AWAY kind={k} yaw={separation:.2f} player={pawn.get_actor_location()}")
        check_pose(k,p,"early")
        yield from wait(28)
        check_pose(k,p,"near")
        if k==5:
            meadow=p
            landing=observed(k,p).get_world_location()
        if k==0:
            until=gs.get_time_seconds(world)+23.
            while gs.get_time_seconds(world)<until:
                yield from wait(18)
                check_pose(k,p,"pass")
        u.log(f"WILDS_DEPART kind={k} observer={pawn.get_actor_location()}")
        stand(start if k==0 else p+v(-1120,0,0))
        yield from wait(125)
        check_pose(k,p,"settled")
        u.log(f"WILDS_END kind={k}")
        stand(start)
        yield from wait(12)
    # Re-approach the resting animal from the destination of its
    # previously observed escape. Use the measured lane, never a seed.
    assert land.select_face(0)
    yield from wait(42)
    send("Input.+key V")
    yield from wait(2)
    send("Input.-key V")
    yield from wait(16)
    u.log(f"WILDS_BLOCK site={meadow}")
    stand(landing)
    face_away(meadow)
    yield from wait(34)
    check_pose(5,meadow,"hold")
    p=meadow
    pc.toggle_clean_view()
    cam=pawn.get_component_by_class(u.CameraComponent)
    cam.set_editor_property("use_pawn_control_rotation",False)
    cam.set_absolute(True,True,False)
    eye=p+v(515,-51,165)
    target=p+v(48,130,28)
    cam.set_world_location_and_rotation(eye,u.MathLibrary.find_look_at_rotation(eye,target),False,True)
    gs_mgr=gs.get_player_camera_manager(world,0)
    send("FOV 49")
    cam.set_field_of_view(49.)
    run=f"Encounter{int(time.time())}"
    yield from wait(13)
    send(f"Shot filename={run}-hold-0000.png -nosuffix")
    yield from wait(4)
    stand(start)
    yield from wait(125)
    u.log("WILDS_UNBLOCK")

    # Second pass with a fixed inspection camera in daylight. Walk forward
    # normally from outside hearing range. No animal is moved by this script.
    p=meadow
    stand(p+v(-1200,0,0))
    pc.set_control_rotation(u.Rotator(pitch=0.,yaw=0.,roll=0.))
    yield from wait(34)
    u.log(f"WILDS_FOOTPATH prefix={run} site={p}")
    origin=pawn.get_actor_location()
    send("Input.+key W")
    for i in range(64):
        if i==48:
            send("Input.-key W")
        if i%8==0:
            travel=pawn.get_actor_location()-origin
            u.log(f"WILDS_FOOTSTEP i={i} cm={travel.x:.1f} lateral={travel.y:.1f} speed={pawn.get_velocity().length():.1f} eyeError={(eye-gs_mgr.get_camera_location()).length():.2f}")
        send(f"Shot filename={run}-bound-{i:04d}.png -nosuffix")
        yield
    yield from wait(6)
    u.log("WILDS_ENCOUNTER completed. Validate each alarm pair separately.")


def chase(world,pawn,wild):
    """First-person W pursuit, then approach from the last exit side."""
    pc=pawn.get_controller()
    land=gs.get_actor_of_class(world,u.Island)
    camera=gs.get_player_camera_manager(world,0)
    start=pawn.get_actor_location()
    site=min(wild.review_sites(5),key=lambda p:(p-start).length())
    send=lambda text:u.SystemLibrary.execute_console_command(world,text,pc)
    send("Input.+key V")
    yield from wait(2)
    send("Input.-key V")
    yield from wait(35)
    body=min((m for m in wild.get_components_by_class(u.ProceduralMeshComponent)
              if m.is_visible() and "Brush rabbit" in map(str,m.get_editor_property("component_tags"))),
             key=lambda m:(m.get_world_location()-site).length())
    assert (body.get_world_location()-site).length()<30.
    prefix=f"Chase{int(time.time())}"
    u.log(f"WILDS_CHASE start x={site.x:.2f} y={site.y:.2f} prefix={prefix}")
    last=body.get_world_location()
    exit_vector=None

    def follow(tag,count,walking):
        nonlocal last,exit_vector
        film_to=0
        if walking:
            send("Input.+key W")
        for i in range(count):
            assert body.is_visible() and (body.get_world_location()-last).length()<105., "lost body continuity"
            b=body.get_world_location()
            p=pawn.get_actor_location()
            dx,dy=b.x-last.x,b.y-last.y
            travel=(dx*dx+dy*dy)**.5
            if travel>2.:
                exit_vector=v(dx/travel,dy/travel,0)
            aim=u.MathLibrary.find_look_at_rotation(camera.get_camera_location(),b)
            pc.set_control_rotation(aim)
            u.log(f"WILDS_STEP stage={tag} i={i} x={p.x:.2f} y={p.y:.2f} bx={b.x:.2f} by={b.y:.2f} t={gs.get_time_seconds(world):.4f}")
            if tag=="browse" and travel>.05:
                film_to=i+8
            if "-WildsFilm" in args and ((tag=="browse" and (i<film_to or i%24==0)) or
                                        (tag!="browse" and (tag!="pursuit" or i>=30))):
                send(f"Shot filename={prefix}-{tag}-{i:04d}.png -nosuffix")
            last=b
            yield
        if walking:
            send("Input.-key W")

    yield from follow("pursuit",144,True)
    yield from follow("still",30,False)
    assert exit_vector is not None
    # Move only the disposable walker. Verify the path beyond the
    # initial escape responds to a new pressure from the other side.
    q=last+exit_vector*95.
    ground=land.sample_environment(q)
    assert ground.valid and not ground.water.valid
    u.log(f"WILDS_CHASE reverse x={q.x:.2f} y={q.y:.2f}")
    pawn.set_actor_location(v(q.x,q.y,ground.floor_z+113.),False,True)
    yield from follow("reverse",48,False)
    if "-WildsBrowse" in args:
        u.log("WILDS_CHASE browse")
        # Keep both the same creature and the same walker in place.
        # The rabbit must have left danger before it starts browsing.
        yield from follow("browse",672,False)
    assert any((site-p).length()<.1 for p in wild.review_sites(5))
    u.log("WILDS_CHASE done")


def tick(dt):
    global routine, frame
    if ended:
        if not level.is_in_play_in_editor() or time.monotonic()>limit:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            u.log("WILDS_ROUTE DEFER player")
            finish()
            return
        assert time.monotonic()<limit, "review timeout"
        if routine is None:
            if not level.is_in_play_in_editor():
                return
            worlds = u.EditorLevelLibrary.get_pie_worlds(False)
            host = next((w for w in worlds if gs.get_game_mode(w)),None)
            if not host or gs.get_time_seconds(host)<1.:
                return
            groups = gs.get_actor_of_class(host,u.LivingWilds)
            pawn = gs.get_player_character(host,0)
            if not pawn or not pawn.get_controller() or not groups or not groups.review_sites(0):
                assert gs.get_time_seconds(host)<12., "missing host wildlife or pawn"
                return
            if pair:
                peer = next((w for w in worlds if not gs.get_game_mode(w)),None)
                if not peer or not gs.get_player_character(peer,0):
                    return
                remote = gs.get_actor_of_class(peer,u.LivingWilds)
                if not remote or remote.review_census()<0:
                    return
                routine = dual(host,peer,groups,remote)
            elif "-WildsRabbit" in args:
                routine = chase(host,pawn,groups)
            else:
                routine = approach(host,pawn,groups) if "-WildsApproach" in args else walk(host,pawn,groups)
        frame += 1
        next(routine)
    except StopIteration:
        finish()
    except Exception:
        u.log_error("WILDS_ROUTE FAIL "+traceback.format_exc())
        finish()


token = u.register_slate_post_tick_callback(tick)
try:
    if not pair:
        level.editor_request_begin_play()
    else:
        settings=level.get_play_settings()
        settings.set_editor_property("play_net_mode",u.PlayNetMode.PIE_LISTEN_SERVER)
        settings.set_editor_property("run_under_one_process",True)
        settings.set_editor_property("play_number_of_clients",2)
        settings.set_editor_property("launch_separate_server",False)
        level.editor_request_begin_play_with_settings(settings)
except Exception:
    u.log_error(traceback.format_exc())
    finish()
