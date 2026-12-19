"""Core Windward reference cameras. Disposable single-player PIE only."""
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

flags = set(u.SystemLibrary.get_command_line().split())
survey = "-GenesisSurvey" in flags
watershed = "-ValleyWatershed" in flags
escarpment = "-ValleyEscarpment" in flags
if escarpment:
    assert watershed
if watershed:
    assert survey and "-VerdantGenesis" in flags
    assert not flags & {"-ValleyBedrock","-ValleyDuff","-ValleyPebbles","-ValleyOutcrop"}
if survey:
    assert "-VerdantReview" in flags and "-WaymarkTest" in flags
    assert not flags & {"-GroveTrial","-TerraTrial","-ArborReview","-ContactReview","-RibsReview"}
assert {"-unattended", "-RenderOffscreen", "-WaymarkTest", "-FaceControls"} <= flags
assert len({"-VerdantReview", "-ResponseReview"} & flags)==1
surfaces = {"-ValleyDuff": "F1", "-ValleyPebbles": "F2", "-ValleyBedrock": "F4"}
assert len(surfaces.keys() & flags)<=1
if "-ValleyDistance" in flags:
    assert "-ValleyBedrock" in flags and "-VerdantReview" in flags
    surfaces["-ValleyBedrock"]="F4B"
outcrops = len({"-TerraNorth", "-ValleyOutcrop"} & flags)
if outcrops:
    assert "-VerdantReview" in flags and "-ValleyBedrock" in flags
    assert ("-ValleyOutcrop" in flags)==("-TerraTrial" in flags)
    assert not flags & {"-ValleyLedge", "-TerraCrest"}
if {"-FordBanks","-MeadowDrifts"} & flags:
    assert {"-GroveWalk", "-GroveTrial"} <= flags
if "-ArborRoots" in flags:
    assert "-ArborReview" in flags and "-ArborControl" not in flags
if "-ResponseReview" in flags:
    # Observe normal defaults without activating the comparison overrides.
    assert "-HerbReview" in flags
    assert not flags & {"-ArborReview","-ArborControl","-TerraTrial","-GroveTrial",
                        "-ValleyDuff","-ValleyPebbles","-ValleyBedrock","-ShingleTrial","-HerbControl"}
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
gs = u.GameplayStatics
v = u.Vector
deadline = time.monotonic() + 160
ending = False
route = None


def wait(n):
    for _ in range(n):
        yield


def valley(world, pawn, land):
    pc = pawn.get_controller()
    camera = pawn.get_component_by_class(u.CameraComponent)
    manager = gs.get_player_camera_manager(world, 0)
    pc.toggle_clean_view()
    land.set_editor_property("transition_seconds", 2.)
    face = next((int(s.split("=")[1]) for s in flags if s.startswith("-ValleyFace=")), 0)
    assert 0 <= face < 5 and land.select_face(face)
    origin = land.get_actor_location()

    def command(cmd):
        u.SystemLibrary.execute_console_command(world, cmd, pc)

    def point(x, y, h):
        p = origin + v(x, y, 0.)
        env = land.sample_environment(p)
        assert env.valid
        return v(p.x, p.y, env.floor_z+h)

    # Fixed camera stations on the existing island. Move the disposable
    # observer to bring ordinary streaming and local detail to each station.
    yield from wait(432)
    if "-HerbReview" in flags:
        import runpy
        from pathlib import Path
        response = runpy.run_path(str(Path(__file__).with_name("Response.py")))
        yield from response["review"](world,pawn,land,command,flags)
        return
    selected = [name for flag, name in surfaces.items() if flag in flags]
    if selected or watershed:
        import runpy
        from pathlib import Path
        bindings = runpy.run_path(str(Path(__file__).parent / "Aesthetica" / "Bindings.py"))
        if watershed:
            bindings["verify_watershed"](land,escarpment=escarpment)
        else:
            edition, = selected
            bindings["verify"](land, edition, shoulder="-ValleyShoulder" in flags)
        if "-ValleyLedge" in flags:
            bindings["verify_ledge"](land)
        if outcrops:
            bindings["verify_outcrop"](land, expected=outcrops, edition=edition)
    # Survey perpendicular to the fitted reach nearest the walker's ford.
    # Compare the same dry banks, wet edge and core during both traversals.
    path = land.trace_creek_course()
    assert len(path) > 2
    if survey:
        for i in (0,len(path)//2,len(path)-1):
            q = path[i] - origin
            u.log(f"SURVEY_COURSE index={i} cm={q.x:.3f},{q.y:.3f},{q.z:.3f}")
    u.log(f"VALLEY_STOCK trees={land.get_editor_property('tree_cover'):.9f} "
          f"grass={land.get_editor_property('grass_cover'):.9f} course={len(path)}")
    ford = origin + v(-584.,-1698.,0.)
    k = min(range(1,len(path)-1), key=lambda i: (path[i].x-ford.x)**2+(path[i].y-ford.y)**2)
    axis = path[k+1]-path[k-1]
    side = v(-axis.y,axis.x,0.)
    side = side*(25./side.length())

    def section(step):
        contacts = []
        wet = 0
        for j in range(-20,21):
            q = land.sample_environment(path[k]+side*float(j))
            assert q.valid
            w = q.water
            cell = f"{q.floor_z:.4f}"
            if w.valid:
                assert w.is_creek and w.surface_z > q.floor_z
                wet += 1
                flow = w.particle_velocity
                cell += f",{w.surface_z:.4f},{flow.x:.4f},{flow.y:.4f},{flow.z:.4f}"
            contacts.append(cell)
        assert 0 < wet < len(contacts) and "," not in contacts[0]+contacts[-1]
        u.log(f"VALLEY_FORD step={step} segment={k} wet={wet} cm="+" ".join(contacts))

    camera.set_editor_property("use_pawn_control_rotation", False)
    camera.set_absolute(True, True, False)
    command("FOV 83")
    camera.set_field_of_view(83.)
    command("CsvProfile Start")
    for name, start, end, aim in STATIONS:
        if survey:
            # Equal eye positions in island coordinates even if the ground moved.
            a, b, focus = (origin + v(*xyz) for xyz in (start,end,aim))
        else:
            a, b, focus = point(*start), point(*end), point(*aim)
        line = (b-a)*(1./(b-a).length())
        here = a - line*300.
        pawn.set_actor_location(point(here.x-origin.x, here.y-origin.y, 115.), False, True)
        def set_pose(eye):
            rotation = u.MathLibrary.find_look_at_rotation(eye, focus)
            camera.set_world_location_and_rotation(eye, rotation, False, True)
            return rotation
        set_pose(a)
        yield from wait(68)
        u.log(f"VALLEY_BEGIN {name} t={gs.get_time_seconds(world):.4f}")
        for step in range(97):
            alpha = 1.-abs(48-step)/48.
            eye = a+(b-a)*alpha
            angle = set_pose(eye)
            yield
            if step % 8:
                continue
            seen = manager.get_camera_location()
            r = manager.get_camera_rotation()
            sample = land.sample_environment(seen)
            error = max(abs((r.yaw-angle.yaw+180)%360-180), abs(r.pitch-angle.pitch))
            assert sample.valid and seen.z>sample.floor_z and (seen-eye).length()<3. and error<.25, (name,step,seen,eye,r,error)
            assert abs(manager.get_fov_angle()-83.)<.2
            if name=="V03" and step in (0,48,96):
                section(step)
            label = f"{name}-{step:03d}"
            u.log(f"VALLEY_FRAME {label} face={face} t={gs.get_time_seconds(world):.4f} "
                  f"eye={seen.x:.3f},{seen.y:.3f},{seen.z:.3f} yaw={r.yaw:.3f} pitch={r.pitch:.3f} "
                  f"fov={manager.get_fov_angle():.2f} sun={sample.climate.elevation:.3f} "
                  f"rain={sample.rain:.4f} wet={sample.wetness:.4f} clearance={seen.z-sample.floor_z:.2f}")
            command(f"Shot filename=Valley-{label}.png -nosuffix")
        yield from wait(4)
    command("CsvProfile Stop")
    yield from wait(32)
    if selected or watershed:
        command("ListTextures -CSV")
    u.log("VALLEY PASS")


# Island-local XY and eye height above the actual carved floor, in cm.
STATIONS = (
    ("V01", (1100,15200,172), (1100,14900,172), (2500,0,1500)),
    ("V02", (-600,6000,160), (-350,6350,160), (400,7200,260)),
    ("V03", (-614,-1693,160), (-947,-1640,160), (-1580,-1470,30)),
    ("V04", (4434,57,156), (5634,57,156), (6214,177,55)),
    ("V05", (-564,1690,150), (-783,1740,110), (-974,1765,53)),
    ("V01-slope", (5600,-5600,165), (5600,-6200,165), (5600,-8700,125)),
    ("V05-strata", (5600,-7500,156), (5600,-8000,156), (5600,-8700,95)),
    ("V02-path", (1109,57,167), (2439,57,167), (3730,0,180)),
)


if survey:
    STATIONS = (
        ("Watershed", (38200,-21200,24700), (34200,-15500,22900), (0,0,3600)),
        ("Divide", (-18000,-32000,16700), (-9800,-29300,15900), (0,12800,6200)),
        ("Estuary", (22900,3700,13300), (19100,2500,12600), (1800,-1800,900)),
    )

if "-RibsReview" in flags:
    STATIONS += (("V01-ribs", (6800,-10200,165), (6400,-10300,165), (6000,-10400,10)),)

if "-ContactReview" in flags:
    # Supplemental, mirrored in both arms. Look across the formerly exposed
    # Break tips and along the shelf rather than straight up its face.
    STATIONS += (
        ("V02-roots", (-102,6464,58), (150,6397,58), (58,6557,8)),
        ("V05-edge", (6350,-8700,65), (6350,-8810,65), (5980,-8938,5)),
    )


def tick(_dt):
    global ending, route, deadline
    if ending:
        if not level.is_in_play_in_editor() or time.monotonic()>deadline:
            u.unregister_slate_post_tick_callback(token)
            u.SystemLibrary.quit_editor()
        return
    try:
        assert not player_launched() and time.monotonic()<deadline, "deferred or timed out"
        if route is None:
            if not level.is_in_play_in_editor():
                return
            worlds = u.EditorLevelLibrary.get_pie_worlds(False)
            if not worlds or gs.get_time_seconds(worlds[0]) < 1.:
                return
            assert len(worlds)==1
            w = worlds[0]
            pawn = gs.get_player_character(w,0)
            island = gs.get_actor_of_class(w,u.Island)
            if not pawn or not pawn.get_controller() or not island or not island.sample_environment(pawn.get_actor_location()).valid:
                return
            route = valley(w,pawn,island)
        next(route)
        return
    except StopIteration:
        pass
    except Exception:
        u.log_error("VALLEY FAIL "+traceback.format_exc())
    ending = True
    deadline = time.monotonic()+10.
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


token = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
