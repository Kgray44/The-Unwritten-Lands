"""Short fitted Windward profile with no photography or fixed clock. Run once per arm."""
import math
import time
import traceback
import unreal as u
from GenesisPlayer import player_launched

flags = set(u.SystemLibrary.get_command_line().split())
assert {"-GazeTempo", "-WaymarkTest", "-unattended", "-csvGpuStats"} <= flags
assert not flags.intersection({"-ExplorerCourse", "-benchmark", "-Deterministic", "-Embodiment"})
trial = "-FreeGaze" in flags
# Keep the early run reproducible. The optional settled run starts its
# entire route later, without dropping any rows from the measured window.
ready_at = 10. if "-GazeSettle" in flags else 3.
gs = u.GameplayStatics
editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
level = u.get_editor_subsystem(u.LevelEditorSubsystem)
deadline = time.monotonic()+120
done = False
route = None
fir=None
if "-GazeFirCost" in flags:
    import runpy
    from pathlib import Path
    assert trial and "-RenderOffscreen" in flags and "-GazeSettle" in flags
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir()))
    try:
        fixture=runpy.run_path(str(root/"Tests/FreeGaze/Sightline.py"))
        assets=runpy.run_path(str(root/"Tools/FreeGaze/FirSightline.py"))
        original=u.load_asset(assets["environment"]+"MI_NaniteNeedles")
        if "-GazeSightline" in flags:
            collection,instance=assets["load"]()
            fir=fixture["Sightline"](collection,instance,original,True)
        else:
            coast=gs.get_actor_of_class(editor.get_editor_world(),u.Island)
            assert (coast.get_editor_property("spruce_override") or
                    coast.get_editor_property("spruce").get_material(0))==original
    except Exception:
        u.SystemLibrary.quit_editor()
        raise
quality = ("sg.ShadowQuality", "sg.PostProcessQuality", "sg.EffectsQuality",
           "sg.ReflectionQuality", "sg.GlobalIlluminationQuality", "sg.TextureQuality",
           "sg.ResolutionQuality", "r.Streaming.PoolSize", "r.ScreenPercentage", "t.MaxFPS", "r.VSync")


def finish(result):
    global done, deadline
    done = True
    if fir:
        fir.restore()
    u.log("GAZE_TEMPO "+result)
    deadline = time.monotonic()+6
    if level.is_in_play_in_editor():
        level.editor_request_end_play()


class Tempo:
    def __init__(self, world, pawn):
        self.world, self.pawn = world, pawn
        self.pc = pawn.get_controller()
        self.cam = gs.get_player_camera_manager(world, 0)
        if fir:
            # Check the live binding before the measured window. No
            # per-frame Python reads or material writes during profiling.
            fir.bind(world)
            assert u.MaterialLibrary.get_vector_parameter_value(world,fir.collection,"GazeOrigin").a==1.
        self.start = gs.get_time_seconds(world)
        self.pos = pawn.get_actor_location()
        self.hud = self.pc.get_hud()
        self.hud.set_editor_property("show_hud", False)
        self.align()
        self.events = [(.6, "begin"), (1., "+LeftAlt"), (1.12, "+MouseX 120"),
                       (1.12, "+MouseX 0"), (1.5, "-LeftAlt"), (1.61, "-MouseX"),
                       (2., "align"), (2.6, "+W"), (3.3, "V"), (4.4, "V"),
                       (4.85, "+LeftShift"), (5.35, "V"), (6., "V"), (6.15, "V"),
                       (6.8, "V"), (7.6, "-LeftShift"), (7.77, "-W"),
                       (8.1, "+D"), (8.2, "V"), (9., "V"), (9.35, "-D"), (10.8, "end")]
        self.peak = self.walk = self.strafe = self.turn = self.independent = 0.
        self.delay = 0.
        self.switches = 0
        self.close = set()
        self.stopped = None

    def align(self):
        self.pc.set_control_rotation(u.Rotator(yaw=0., pitch=-9.))

    def signature(self):
        assert not self.hud.get_editor_property("show_hud")
        w, h = self.pc.get_viewport_size()
        assert w > 0 and h > 0
        values = tuple(u.SystemLibrary.get_console_variable_float_value(k) for k in quality)
        u.log(f"GAZE_TEMPO viewport={w}x{h} tuning={values}")

    def step(self, pawn):
        assert self.pawn == pawn and self.pc.get_view_target() == pawn and self.pc == pawn.get_controller()
        elapsed = gs.get_time_seconds(self.world)-self.start
        if self.stopped is not None:
            if elapsed-self.stopped > 1.8:
                finish("PASS "+self.summary)
            return
        position = pawn.get_actor_location()
        arm = (self.cam.get_camera_location()-position).length()
        rotation = self.cam.get_camera_rotation()
        assert 0 < arm < 600 and abs(rotation.roll) < .15 and math.isfinite(rotation.yaw)
        if 1.12 < elapsed < 1.5:
            self.turn = max(self.turn, abs((rotation.yaw+180)%360-180))
            self.independent = max(self.independent, abs((rotation.yaw-self.pc.get_control_rotation().yaw+180)%360-180))
        velocity = pawn.get_velocity()
        if 3. < elapsed < 4.7:
            self.walk = max(self.walk, velocity.x)
        if 5. < elapsed < 7.5:
            self.peak = max(self.peak, velocity.x)
        if 8.3 < elapsed < 9.3:
            self.strafe = max(self.strafe, velocity.y)
        if arm < 120 and self.switches in (1, 3, 5, 7):
            self.close.add(self.switches)
        if elapsed < self.events[0][0]:
            return
        target, action = self.events.pop(0)
        self.delay = max(self.delay, elapsed-target)
        def command(value):
            u.SystemLibrary.execute_console_command(self.world, value, self.pc)
        if action == "begin":
            self.signature()
            command("CsvProfile START")
        elif action == "align":
            self.align()
        elif action == "V":
            self.pc.toggle_view()
            self.switches += 1
        elif action == "end":
            command("CsvProfile STOP")
            self.signature()
            self.stopped = elapsed
            delta = position-self.pos
            self.summary = (f"x_cm={delta.x:.1f} y_cm={delta.y:.1f} peak_vx={self.peak:.1f} "
                            f"walk={self.walk:.1f} strafe={self.strafe:.1f} switches={self.switches} "
                            f"close={len(self.close)} yaw={self.turn:.2f} orbit={self.independent:.2f} "
                            f"max_late={self.delay:.3f} arm={arm:.1f}")
            u.log("GAZE_TEMPO_RESULT "+self.summary)
            assert self.turn > 5. and (not trial or self.independent > 5.)
            assert self.walk > 350 and 755 < self.peak < 765 and self.strafe > 350
            assert self.switches == 8 and len(self.close)==4 and arm > 240.
            assert not self.pc.local_walk_state().first_person and velocity.length() < 2
            assert pawn.character_movement.is_moving_on_ground() and self.delay < .2
        else:
            # Removing any UE forced key flushes the entire held set.
            command("Input."+action[0]+"key "+action[1:])


def tick(dt):
    global route
    if done:
        if not level.is_in_play_in_editor() or time.monotonic() >= deadline:
            u.unregister_slate_post_tick_callback(handle)
            u.SystemLibrary.quit_editor()
        return
    try:
        if player_launched():
            finish("DEFER")
            return
        assert time.monotonic() < deadline
        world = editor.get_game_world()
        if not world or gs.get_time_seconds(world)<ready_at:
            return
        pawn = gs.get_player_character(world, 0)
        if not route:
            if not pawn or not pawn.character_movement.is_moving_on_ground():
                return
            route = Tempo(world, pawn)
        route.step(pawn)
    except Exception:
        u.log_error(traceback.format_exc())
        finish("FAIL")


handle = u.register_slate_post_tick_callback(tick)
level.editor_request_begin_play()
