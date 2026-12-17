"""Dedicated editor runs only. -ShoreWalk replaces the short input test with
a +X sprint of up to 30 seconds. Add -CoastShots separately for visual QA.
"""
import math
import time
import traceback
import unreal as u
from GenesisMetrics import PieMetrics
from GenesisPlayer import player_launched

cmdline = u.SystemLibrary.get_command_line()
shore = "-ShoreWalk" in cmdline
shots = "-CoastShots" in cmdline
metrics = PieMetrics() if shore or "-GenesisMetrics" in cmdline else None
horizon = "-HorizonTest" in cmdline
sunset = "-SunsetTest" in cmdline
sun_start = None
graphics = "-QualityTest" in cmdline
audit = "-FrameAudit" in cmdline
balanced = "-BalancedRoute" in cmdline
assert not (audit and shots)
assert not (balanced and graphics)
changes = [(1., "G"), (3., "G"), (5., "G"), (7., "G")]
release_key = None
quality_groups = ("sg.ShadowQuality", "sg.PostProcessQuality", "sg.EffectsQuality",
                  "sg.ReflectionQuality", "sg.GlobalIlluminationQuality",
                  "sg.TextureQuality", "sg.ResolutionQuality", "r.Streaming.PoolSize")
baseline = None

def quality_state():
    return tuple(u.SystemLibrary.get_console_variable_float_value(key) for key in quality_groups)

level = u.get_editor_subsystem(u.LevelEditorSubsystem)
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
events = [(1, "Input.+key W"), (1.35, "Input.+key MouseX 1"),
          (1.65, "Input.-key MouseX"), (1.7, "Input.+key SpaceBar"),
          (1.95, "Input.-key SpaceBar"), (2.3, "Input.-key W")]
if horizon:
    events += [(1.1, "Input.+key LeftShift"), (1.3, "Input.+key V"),
               (1.3, "Input.-key V"), (2.15, "Input.-key LeftShift"),
               (2.75, "Input.+key V"), (2.75, "Input.-key V")]
    events.sort()
views = set()
start = None
peak = -1e9
ending = False
frames = 0
deadline = time.monotonic() + 45
route = None


def crossing_cm(island):
    # Along the y=0 row the generated mesh interpolates linearly between
    # samples. Recompute the first crossing for each seed, never move the pawn.
    step = island.get_editor_property("recipe").get_editor_property("radius") / 128
    prev = island.elevation_metres(u.Vector2D(0, 0))
    for i in range(1, 129):
        h = island.elevation_metres(u.Vector2D(i * step, 0))
        if prev > 0 >= h:
            return (i - 1 + prev / (prev - h)) * step * 100
        prev = h
    raise RuntimeError("No +X coastline found")


class ShoreWalk:
    def __init__(self, world, pawn, pos, yaw):
        island = u.GameplayStatics.get_actor_of_class(world, u.Island)
        self.island = island
        if "-SwellTest" in cmdline:
            from SwellProbe import check_swell
            check_swell(island, True)
        self.step = island.get_editor_property("recipe").get_editor_property("radius") / 128
        self.half_height = pawn.capsule_component.get_scaled_capsule_half_height()
        self.origin = island.get_actor_location()
        if math.hypot(pos.x-self.origin.x, pos.y-self.origin.y) > 5 or abs(yaw) > 0.1:
            raise RuntimeError("ShoreWalk requires a new world, origin spawn and +X heading")
        self.pawn = pawn
        self.coast = crossing_cm(island)
        self.max_x = 0
        self.last_ground = 0
        self.next_sample = 0
        self.sprint = self.stop = self.toggle = self.near = None
        self.release_v = False
        self.far = False
        self.peak_speed = 0
        self.lens = 0
        self.focus_test = "-InspectTest" in cmdline
        self.wind_test = "-WindTest" in cmdline
        self.gust_display = "-GustDisplay" in cmdline
        if self.gust_display:
            assert self.wind_test and self.focus_test
            self.overlay = pawn.get_controller().get_hud()
            assert not self.overlay.get_editor_property("show_gusts")
        self.wind_stage = 0
        self.wind_release = False
        self.wind_last = None
        if self.wind_test:
            self.surface = next(c for c in island.get_components_by_class(u.ProceduralMeshComponent)
                                if c.get_name() == "Tide").get_material(0)
        self.glint_test = self.focus_test and shots and "-GlintTest" in cmdline
        self.trials = 0
        u.log(f"GENESIS_SHORE coast_cm={self.coast:.1f} captures={shots}")

    def tick(self, world, pawn, pos, t, grounded):
        def send(command):
            u.SystemLibrary.execute_console_command(world, command, pawn.get_controller())

        if self.wind_test:
            now = u.GameplayStatics.get_time_seconds(world)
            air = self.island.wind_at(now).length()
            gain = self.island.swell_at(now)
            observed = self.surface.get_scalar_parameter_value("SwellGain")
            assert abs(observed-gain) < .055
            if self.wind_last:
                last_air, last_gain, last_time = self.wind_last
                assert abs(air-last_air) < 1.6*(now-last_time)+.005
                assert abs(gain-last_gain) < .06*(now-last_time)+.002
            self.wind_last = air, gain, now
            if self.wind_release:
                send("Input.-key Y")
                self.wind_release = False
            elif self.wind_stage < 3 and t > (.15, 4., 5.)[self.wind_stage]:
                u.log(f"GENESIS_FRONT stage={self.wind_stage} air={air:.3f} swell={gain:.3f}")
                if self.wind_stage == 1:
                    assert 9 < air < 12 and 1.02 < gain < 1.14
                    self.before = air
                if self.wind_stage == 2:
                    assert air < self.before
                send("Input.+key Y")
                self.wind_release = True
                self.wind_stage += 1
            elif self.wind_stage == 3 and t>12.:
                u.log(f"GENESIS_FRONT settled air={air:.3f} swell={gain:.3f} material={observed:.3f}")
                assert air>13 and 1.25 < gain < 1.5
                self.wind_stage += 1

        x, y, z = pos.x-self.origin.x, pos.y-self.origin.y, pos.z-self.origin.z
        # Hold the synthetic route on +X even if an external mouse moves during PIE.
        heading = -32 if self.lens else 0
        pawn.get_controller().set_control_rotation(u.Rotator(roll=0, pitch=-6, yaw=heading))
        if pawn != self.pawn or x < self.max_x - 100 or abs(y) > 100:
            raise RuntimeError(f"Route mismatch at {pos}, max X {self.max_x}, same pawn {pawn==self.pawn}")
        if grounded:
            self.last_ground = t
            # Grounded alone can be a false positive if physics reused another island's collision.
            grid = x / (100 * self.step)
            col = math.floor(grid)
            ha = self.island.elevation_metres(u.Vector2D(col*self.step, 0))
            hb = self.island.elevation_metres(u.Vector2D((col+1)*self.step, 0))
            expected = (ha + (hb-ha)*(grid-col)) * 100
            err = z - self.half_height - expected
            if abs(err) > 30:
                raise RuntimeError(f"Collision mismatch x={x:.1f} feet_error_cm={err:.1f}")
        if z <= 24 or t - self.last_ground > 1.2 or not all(map(math.isfinite, (x, y, z))):
            raise RuntimeError(f"Unsafe fall at {pos}")
        self.max_x = max(self.max_x, x)
        speed = pawn.get_velocity().x
        self.peak_speed = max(speed, self.peak_speed)
        eye = u.GameplayStatics.get_player_camera_manager(world, 0).get_camera_location()
        gap = math.dist((eye.x, eye.y, eye.z), (pos.x, pos.y, pos.z))
        if t >= self.next_sample:
            self.next_sample += 1
            if self.gust_display:
                if self.next_sample==1:
                    send("Input.+key J")
                    send("Input.-key J")
                elif self.next_sample in (2,7):
                    assert self.overlay.get_editor_property("show_gusts")
                    wind=self.island.wind_at(now)
                    line=[self.island.gust_at(pos+u.Vector(wind.x,wind.y,0.)*(offset/air),now,0.)
                          for offset in (-1500.,0.,1500.)]
                    assert all(0.<=g<=1. for g in line)
                    u.log(f"GENESIS_GUSTS mean={air:.2f} samples={line}")
            u.log(f"GENESIS_ROUTE t={t:.2f} x_cm={x:.1f} y_cm={y:.1f} z_cm={z:.1f} vx={speed:.1f} gap_cm={gap:.1f} grounded={grounded}")
            if shots and self.next_sample in (2,7):
                send("Shot")
        if self.release_v:
            send("Input.-key V")
            self.release_v = False
            return False
        if self.sprint is None:
            if t >= 2:
                self.sprint = t
                if audit:
                    send("CsvProfile START")
                send("Input.+key LeftShift")
                send("Input.+key W")
            return False
        if self.stop is None:
            if x >= self.coast - 300 or t - self.sprint >= 30:
                send("Input.-key W")
                send("Input.-key LeftShift")
                self.stop = t
                if audit:
                    send("CsvProfile STOP")
                u.log(f"GENESIS_STOP elapsed_s={t-self.sprint:.2f} x_cm={x:.1f} peak_vx={self.peak_speed:.1f}")
            return False
        # Capture both views at rest from the same location, keeping a full
        # settling window after the switch. A forced V must last just one tick.
        if t - self.stop < 1:
            return False
        if not grounded or abs(speed) > 5 or not 0 < self.coast - x <= 400 or self.peak_speed < 600:
            raise RuntimeError(f"Failed dry sprint stop at {pos}, vx={speed}")
        if not self.far:
            if gap <= 200:
                raise RuntimeError("Missing third-person shore view")
            self.far = True
            u.log(f"GENESIS_CAMERA shore far gap_cm={gap:.1f} x_cm={x:.1f}")
            if shots:
                send("Shot")
        elif self.toggle is None and t - self.stop >= 2:
            self.toggle = t
            self.release_v = True
            send("Input.+key V")
        elif self.toggle is not None and t - self.toggle >= 1:
            if gap >= 120:
                raise RuntimeError("Missing first-person shore view")
            if self.near is None:
                self.near = t
                u.log(f"GENESIS_CAMERA shore near gap_cm={gap:.1f} x_cm={x:.1f}")
                if shots:
                    send("Shot")
            if not self.focus_test:
                return t - self.near >= 1
            elapsed = t - self.near
            fov = pawn.get_component_by_class(u.CameraComponent).get_editor_property("field_of_view")
            if self.lens == 0 and elapsed >= 1:
                self.original_fov = fov
                self.lens = 1
                if self.glint_test:
                    # PIE-only isolation. Keep a single frame of the water
                    # field across roughness trials. Never edit the asset.
                    self.tide = next(c for c in self.island.get_components_by_class(u.ProceduralMeshComponent)
                                     if c.get_name() == "Tide").get_material(0)
                    self.island.set_actor_tick_enabled(False)
                send("Input.+key RightMouseButton")
            elif self.glint_test and self.lens:
                self.tide.set_scalar_parameter_value("TimeOffset", 28. - u.GameplayStatics.get_time_seconds(world))
                trial = int((elapsed-1.)/1.5)
                if trial >= 6:
                    self.island.set_actor_tick_enabled(True)
                    if "-GoldenTrial" in cmdline:
                        self.tide.set_scalar_parameter_value("CoastalDetail",1.)
                    else:
                        self.tide.set_scalar_parameter_value("WaterRoughness", .094)
                    return True
                if trial == 3 and self.lens == 1:
                    send("Input.-key RightMouseButton")
                    self.lens = 3
                value = (.094, .125, .094)[trial % 3]
                if "-GoldenTrial" in cmdline:
                    value = .060
                    self.tide.set_scalar_parameter_value("PhaseG",0.)
                    self.tide.set_scalar_parameter_value("CoastalDetail",float(trial%3==1))
                if "-OpticsTrial" in cmdline:
                    value = (.094, .060, .094)[trial % 3]
                    self.tide.set_scalar_parameter_value("PhaseG", 0. if trial % 3 == 1 else .12)
                self.tide.set_scalar_parameter_value("WaterRoughness", value)
                if self.trials == trial and elapsed >= 2.1 + trial*1.5:
                    assert abs(fov-(45. if trial<3 else self.original_fov))<.1
                    u.log(f"GENESIS_GLINT trial={trial} fov={fov} roughness={value}")
                    send("Shot")
                    self.trials += 1
            elif self.lens == 1 and elapsed >= 2.5:
                u.log(f"GENESIS_INSPECT from={self.original_fov} focused={fov}")
                if abs(fov - 45.) > .1:
                    raise RuntimeError("Inspection view did not settle")
                if shots:
                    send("Shot")
                self.lens = 2
            elif self.lens == 2 and elapsed >= 3.5:
                if self.gust_display:
                    send("Input.+key J")
                    send("Input.-key J")
                send("Input.-key RightMouseButton")
                self.lens = 3
            elif self.lens == 3 and elapsed >= 4.5:
                if abs(self.original_fov-fov) > .1:
                    raise RuntimeError("Inspection view did not restore")
                u.log(f"GENESIS_INSPECT restored={fov}")
                if self.wind_test:
                    assert self.wind_stage == 4 and gain > 1.55
                if self.gust_display:
                    assert not self.overlay.get_editor_property("show_gusts")
                return True
        return False


def finish(result):
    global ending, deadline
    ending = True
    deadline = time.monotonic() + 10
    if metrics:
        u.log(metrics.report())
    u.log(f"GENESIS_PIE {result} frames={frames}")
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


def test_tick(dt):
    global start, peak, frames, route, deadline
    global sun_start, release_key, baseline
    try:
        if ending:
            if level.is_in_play_in_editor() and time.monotonic() < deadline:
                return
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
            return
        if player_launched():
            finish("DEFER player launched")
            return
        if time.monotonic() > deadline:
            finish("FAIL timeout=" + ("traversal" if start else "possession"))
            return
        world = editor.get_game_world()
        if not world:
            return
        pawn = u.GameplayStatics.get_player_character(world, 0)
        if not pawn or not pawn.get_controller():
            return
        now = u.GameplayStatics.get_time_seconds(world)
        pos = pawn.get_actor_location()
        yaw = pawn.get_control_rotation().yaw
        grounded = pawn.character_movement.is_moving_on_ground()
        if sunset or graphics or balanced:
            if now < 1.0:
                return
            def input_key(direction, key):
                u.SystemLibrary.execute_console_command(world, "Input."+direction+"key "+key, pawn.get_controller())
            if release_key:
                input_key("-", release_key)
                release_key = None
            if sun_start is None:
                sun_start = now
                if sunset:
                    input_key("+", "T")
                    release_key = "T"
                if graphics or balanced:
                    baseline = quality_state()
                return
            elapsed = now - sun_start
            if (graphics or (balanced and len(changes)>2)) and changes and elapsed >= changes[0][0]:
                _, release_key = changes.pop(0)
                observed = quality_state()
                u.log("GENESIS_GRAPHICS before="+str(observed))
                target = 3-len(changes)
                assert observed == (baseline if not target else (target,)*5 + baseline[5:])
                input_key("+",release_key)
                return
            if elapsed < (13 if sunset else 9):
                return
            if not start:
                if balanced:
                    assert quality_state() == (2,)*5 + baseline[5:]
                    u.log("GENESIS_BALANCED groups="+str(quality_state()))
                if graphics:
                    assert not changes and baseline == quality_state()
                    u.log("GENESIS_GRAPHICS restored")
                if sunset:
                    light = u.GameplayStatics.get_actor_of_class(world, u.DirectionalLight)
                    pitch = light.get_actor_rotation().pitch
                    u.log(f"GENESIS_SUNSET pitch={pitch:.2f}")
                    assert abs(pitch+9.)<.2
        if not start:
            if not grounded and now < 8:
                return
            deadline = time.monotonic() + (120 if shore else 45)
            start = now, pos, yaw
            u.log(f"GENESIS_START {pawn.get_name()} {pos} yaw={yaw} grounded={grounded}")
            if shore:
                route = ShoreWalk(world, pawn, pos, yaw)
        t = now - start[0]
        frames += 1
        if metrics:
            metrics.tick()
        if shore:
            if route.tick(world, pawn, pos, t, grounded):
                finish(f"PASS shore x_cm={pos.x:.1f} grounded={grounded} captures={shots}")
            return
        if horizon:
            camera = u.GameplayStatics.get_player_camera_manager(world, 0)
            eye = camera.get_camera_location()
            gap = math.dist((eye.x,eye.y,eye.z), (pos.x,pos.y,pos.z))
            if t > 0.8 and ((gap < 120 and t > 1.65) or gap > 200):
                mode = "near" if gap < 120 else "far"
                if mode not in views:
                    u.log(f"GENESIS_CAMERA {mode} gap_cm={gap} pawn={pawn.get_name()}")
                    views.add(mode)
                    if shots:
                        u.SystemLibrary.execute_console_command(world, "Shot", pawn.get_controller())
        peak = max(peak, pos.z)
        if events and t >= events[0][0]:
            cmd = events.pop(0)[1]
            u.log(f"GENESIS_INPUT {cmd} at {pos} yaw={yaw}")
            u.SystemLibrary.execute_console_command(world, cmd, pawn.get_controller())
        if t >= 4 and not events:
            p = start[1]
            distance = math.hypot(pos.x-p.x, pos.y-p.y)
            turn = abs((yaw-start[2]+180)%360-180)
            rise = peak-p.z
            ok = distance > 60 and turn > 0.1 and rise > 20 and grounded
            if horizon:
                ok = ok and len(views) == 2 and gap > 200
            finish(f"{'PASS' if ok else 'FAIL'} distance_cm={distance} turn_deg={turn} jump_cm={rise} grounded={grounded}")
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL exception")

if "-GoldenTrial" in cmdline:
    assert "-unattended" in cmdline and "-OpticsTrial" not in cmdline and shore
    golden=u.load_asset("/Game/UnwrittenLands/Environment/MI_GoldenCoast")
    assert golden
    u.GameplayStatics.get_actor_of_class(editor.get_editor_world(),u.Island).set_editor_property("ocean_material",golden)
if "-MarramTrial" in cmdline or "-GroundTrial" in cmdline:
    from GroundTrial import apply_ground
    apply_ground(u.GameplayStatics.get_actor_of_class(editor.get_editor_world(),u.Island),cmdline)
if "-CloudTrial" in cmdline:
    assert "-unattended" in cmdline and shore
    try:
        from MarineTrial import add_layer
        add_layer(editor.get_editor_world())
    except Exception:
        u.log_error(traceback.format_exc())
        u.SystemLibrary.quit_editor()
        raise
if any(flag in cmdline for flag in ("-OriginalGrid","-OpticsTrial","-FirTrial","-SecondCoast","-NeedleTrial")):
    assert "-unattended" in cmdline and shore
    # Dedicated editor only. PIE duplicates these overrides. Never save the map.
    coast = u.GameplayStatics.get_actor_of_class(editor.get_editor_world(), u.Island)
    if "-NeedleTrial" in cmdline:
        needles = u.load_asset("/Game/UnwrittenLands/Environment/M_FirNeedles")
        assert needles
        coast.set_editor_property("spruce_override", needles)
    if "-FirTrial" in cmdline:
        fir = u.load_asset("/Game/UnwrittenLands/Environment/SM_Fir")
        assert fir
        coast.set_editor_property("spruce", fir)
    if "-SecondCoast" in cmdline:
        recipe = coast.get_editor_property("recipe")
        recipe.set_editor_property("seed", 87651)
        coast.set_editor_property("recipe", recipe)
    if "-OriginalGrid" in cmdline:
        coast.set_editor_property("shore_detail_depth", 0.)
    if "-OpticsTrial" in cmdline:
        optics = u.load_asset("/Game/UnwrittenLands/Environment/M_CoastalOptics")
        assert optics
        coast.set_editor_property("ocean_material", optics)
u.log("GENESIS_REQUEST_PIE")
level.editor_request_begin_play()
handle = u.register_slate_post_tick_callback(test_tick)
