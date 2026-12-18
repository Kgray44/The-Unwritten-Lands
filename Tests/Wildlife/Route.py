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
limit = time.monotonic()+125.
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
        # Audit-only tags distinguish moving patches. The game never queries
        # this list. A school moves < 1 m and has > 6 m between origins.
        kind=next(i for i,group in enumerate(sites) if any((p-q).length()<.1 for q in group))
        tag=("Silver gull","Varied thrush","Copper butterfly","Lantern beetle","Stream trout","Brush rabbit")[kind]
        limit=(4850.,1000.,600.,600.,85.,350.)[kind]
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
            else:
                routine = walk(host,pawn,groups)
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
