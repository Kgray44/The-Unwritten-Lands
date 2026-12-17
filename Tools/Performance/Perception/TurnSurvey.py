"""O11 standalone PIE census of populated Windward tiles. No assets or settings written.

Dedicated UnrealLease optimization child, -ExecutePythonScript only. Bounds are
cached game-thread values. Ordered local transforms are reconstructed by HISM,
unlike PlantJournal's native pre-submission transforms. Bare keys, asynchronous
tree completion, pixel visibility, savings and exact placement inputs are unknown.
"""
import json
import math
import os
from pathlib import Path
import re
import struct
import time


PREFIX = "GENESIS_TURN "
RECIPE = (1166, 5, 512, 84)
FLAGS = ("-unattended", "-renderoffscreen", "-waymarktest", "-turnsurvey",
         "-deterministic", "-benchmark", "-fps=60", "-meadowaudit")
LEG, TOTAL = 360, 1440


class SurveyError(ValueError):
    pass


def require(ok, reason):
    if not ok:
        raise SurveyError(reason)


def signal_path(env, root):
    p = Path(env.get("UNWRITTEN_REVIEW_YIELD", ""))
    if (Path(env.get("UNWRITTEN_REVIEW_ROOT", "")) == root and p.parent == root / "Evidence"
            and re.fullmatch(r"window-optimization-[0-9]+\.yield", p.name)):
        return p


def authorized(command, env, root, record, pid, parent, now):
    tokens = command.lower().split()
    revision = env.get("O11_TURN_REVISION", "")
    stamps = [record.get(k) for k in ("started", "heartbeat", "expires")]
    return bool(signal_path(env, root) and re.fullmatch("[0-9a-f]{40}", revision)
                and all(tokens.count(flag) == 1 for flag in FLAGS)
                and sum(t.startswith("-fps=") for t in tokens) == 1
                and sum(t.startswith("-executepythonscript=") for t in tokens) == 1
                and not re.search(r"(?i)-(?:game|nullrhi|execcmds|pairaudit|frameaudit|freegaze|"
                                  r"fivefaces|wayfinderreview|companiontest|\w*shots?)\b|csvprofile|screenshot", command)
                and record.get("owner") == "optimization" and record.get("job") == "o11-turn"
                and record.get("revision") == revision and record.get("outcome") == "running"
                and record.get("pid") == parent and record.get("child") == pid
                and all(type(x) in (int, float) and math.isfinite(x) for x in stamps)
                and 0 < stamps[0] <= stamps[1] <= now < stamps[2] <= stamps[1]+151)


def xyz(p):
    return p.x, p.y, p.z


def placement(batch, count):
    """Compare every field without string rounding, struct padding or a hash."""
    rows = bytearray()
    key = None
    for i in range(count):
        tr = batch.get_instance_transform(i, False)
        require(tr is not None, "instance-read")
        p, q, scale = tr.translation, tr.rotation, tr.scale3d
        values = (*xyz(p), *xyz(q), q.w, *xyz(scale))
        require(all(map(math.isfinite, values)) and min(xyz(scale)) > 0, "transform")
        cell = (math.floor(p.x/1200), math.floor(p.y/1200))
        require(key is None or cell == key, "cross-tile")
        key = cell
        rows.extend(struct.pack("<10d", *values))
    return key, bytes(rows)


class Census:
    """Retain only scalar observations for this route. Never keep HISM wrappers."""
    def __init__(self):
        self.live = {}
        self.live_keys = set()
        self.history = {}
        self.samples = self.added = self.removed = self.replaced = 0
        self.returned = self.exact = self.changed = self.returned_plants = 0
        self.peak = self.peak_batch = self.bounds = self.pending_bounds = 0

    def sample(self, entries):
        # entries are (transient component path, batch, cached bound).
        current, cells = {}, set()
        for path, batch, box in entries:
            require(path and path not in current and len(current) < 192, "members")
            count = batch.get_instance_count()
            seed = batch.get_editor_property("instancing_random_seed")
            require(0 < count <= 256 and seed > 0, "batch-size-or-seed")
            if path in self.live:
                key, prior_count, prior_seed = self.live[path]
                require((count, seed) == (prior_count, prior_seed), "live-batch-drift")
            else:
                key, rows = placement(batch, count)
                require(len(self.history) < 256 or key in self.history, "history-cap")
                if key in self.history:
                    # A replacement without an observed absence is not a return.
                    if key in self.live_keys:
                        self.replaced += 1
                    else:
                        self.returned += 1
                        self.returned_plants += count
                        self.exact += int(self.history[key] == (seed, rows))
                    self.changed += int(self.history[key] != (seed, rows))
                else:
                    self.history[key] = (seed, rows)
            require(key not in cells, "duplicate-tile")
            cells.add(key)
            current[path] = (key, count, seed)
            self.peak_batch = max(self.peak_batch, count)
            origin, half, radius = box
            require(all(map(math.isfinite, (*xyz(origin), *xyz(half), radius))), "bounds")
            if min(*xyz(half), radius) > 0:
                self.bounds += 1
            else:
                self.pending_bounds += 1
        require(current, "no-batches")
        if self.samples:
            self.added += len(cells-self.live_keys)
            self.removed += len(self.live_keys-cells)
        else:
            self.initial = len(cells)
        self.samples += 1
        self.peak = max(self.peak, len(cells))
        self.live, self.live_keys = current, cells

    def report(self):
        return dict(samples=self.samples, initial=self.initial, final=len(self.live), peak=self.peak,
                    max_plants=self.peak_batch, distinct=len(self.history), added=self.added,
                    removed=self.removed, replaced=self.replaced, returns=self.returned,
                    exact=self.exact, changed=self.changed, return_plants=self.returned_plants,
                    valid_bounds=self.bounds, unknown_bounds=self.pending_bounds)

    def validate(self):
        require(self.samples == TOTAL+1 and self.initial+self.added == len(self.live)+self.removed,
                "incomplete-census")
        require(self.returned > 0 and self.removed > 0, "no-return")
        require(self.exact == self.returned and not self.changed, "placement-mismatch")


def yaw_error(actual, expected):
    return abs((actual-expected+180) % 360-180)


class Walk:
    def __init__(self, start, x, y):
        require(math.isfinite(start) and math.hypot(x, y) <= 5, "spawn")
        self.start, self.x, self.tick = start, x, 0
        self.reset()

    def reset(self):
        self.peak = self.error = self.lateral = self.air = self.ground = self.sprint = 0
        self.settled = 0
        self.max_gap = 0.

    def advance(self, now, x, y, vx, error, control, camera, fov, grounded, sprint):
        require(all(map(math.isfinite, (now, x, y, vx, error, control, camera, fov))), "nonfinite")
        raw = (now-self.start)*60
        require(abs(raw-round(raw)) < .02 and round(raw) == self.tick+1 and self.tick < TOTAL, "clock")
        index, offset = divmod(self.tick, LEG)
        yaw = 180*(index % 2)
        sign = 1 if yaw == 0 else -1
        self.tick += 1
        require(yaw_error(control, yaw) <= 2 and 1 < fov < 179, "heading")
        if yaw_error(camera, yaw) > 2:
            require(offset < 6 and not self.settled, "camera")
        else:
            self.settled += 1
        self.air = 0 if grounded else self.air+1
        self.lateral = max(self.lateral, abs(y))
        if grounded:
            self.ground += 1
            self.error = max(self.error, abs(error))
        if sprint:
            self.sprint += 1
            self.peak = max(self.peak, vx*sign)
        require(self.air <= 30 and self.error <= 30 and self.lateral <= 100, "footing")
        if offset+1 == LEG:
            distance = sign*(x-self.x)
            require(grounded and self.sprint >= 330 and 700 <= self.peak <= 800
                    and 3300 <= distance <= 4900 and abs(x-(4560 if sign > 0 else 0)) < 1250, "leg")
            out = dict(leg=index+1, tick=self.tick, x_cm=round(x, 2), distance_cm=round(distance, 2),
                       max_y_cm=round(self.lateral, 2), max_error_cm=round(self.error, 2),
                       ground=self.ground, sprint=self.sprint, peak_cm_s=round(self.peak, 2),
                       yaw=yaw, aligned=self.settled, fov=round(fov, 3), max_gap_cm=round(self.max_gap, 2))
            self.x = x
            self.reset()
            return out



def run():
    import unreal as u
    from GenesisPlayer import ROOT, player_launched

    signal = signal_path(os.environ, ROOT)
    command = u.SystemLibrary.get_command_line()

    def verify():
        require(signal, "lease-path")
        with signal.with_suffix(".json").open("rb") as stream:
            raw = stream.read(4097)
        require(len(raw) <= 4096 and authorized(command, os.environ, ROOT, json.loads(raw),
                                               os.getpid(), os.getppid(), time.time()), "lease")

    def emit(label, values):
        u.log(PREFIX+label+" "+json.dumps(values, sort_keys=True, allow_nan=False))

    verify()
    level = u.get_editor_subsystem(u.LevelEditorSubsystem)
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    gs = u.GameplayStatics
    require(not level.is_in_play_in_editor() and not editor.get_game_world(), "existing-session")
    require(gs.get_current_level_name(editor.get_editor_world(), True) == "L_Windward", "editor-map")
    if player_launched() or signal.is_file():
        u.log("GENESIS_REVIEW YIELD player")
        u.log(PREFIX+"DEFER player")
        return

    census = Census()
    deadline = time.monotonic()+120
    check_at = 0.
    ending = result = walk = world = pawn = pc = island = identity = last = None
    held = False

    def send(cmd):
        u.SystemLibrary.execute_console_command(world, cmd, pc)

    def stop(status):
        nonlocal held, result, ending
        result = status
        ending = time.monotonic()+10
        if held:
            held = False
            for key in ("W", "LeftShift"):
                try:
                    send("Input.-key "+key)
                except Exception:
                    result = "FAIL release"
        if level.is_in_play_in_editor():
            level.editor_request_end_play()

    def close():
        try:
            u.unregister_slate_post_tick_callback(handle)
            u.log(PREFIX+result)
        finally:
            u.EditorPythonScripting.set_keep_python_script_alive(False)

    def batches(grass, root):
        parts = island.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent)
        require(len(parts) <= 256, "component-cap")
        require(root, "root")
        for b in parts:
            if b.get_editor_property("static_mesh") != grass:
                continue
            require(b.get_owner() == island and b.get_attach_parent() == root and b.is_visible(), "owner")
            yield b.get_path_name(), b, u.SystemLibrary.get_component_bounds(b)

    def tick(dt):
        nonlocal held, check_at, walk, world, pawn, pc, island, identity, last, result
        try:
            clock = time.monotonic()
            if player_launched() or signal.is_file():
                if result != "DEFER player":
                    u.log("GENESIS_REVIEW YIELD player")
                    if ending is None:
                        return stop("DEFER player")
                    result = "DEFER player"
            if ending is not None:
                if level.is_in_play_in_editor():
                    if clock < ending:
                        return
                    result = "FAIL shutdown"
                if result == "PASS":
                    verify()
                return close()
            require(clock < deadline, "timeout")
            if clock >= check_at:
                verify()
                check_at = clock+1.
            game = editor.get_game_world()
            if not game and walk is None:
                return
            require(game and (world is None or world == game), "world")
            now = gs.get_time_seconds(game)
            if last == now:
                return  # duplicate Slate update
            last = now
            walker = gs.get_player_character(game, 0)
            if walk is None:
                if now < 2 or not walker or not walker.get_controller():
                    return
                world, pawn, pc = game, walker, walker.get_controller()
                require(len(u.EditorLevelLibrary.get_pie_worlds(False)) == 1
                        and not gs.get_player_controller(world, 1), "multiple-players")
                require(gs.get_current_level_name(world, True) == "L_Windward", "game-map")
                islands = gs.get_all_actors_of_class(world, u.Island)
                require(len(islands) == 1, "island-count")
                island = islands[0]
            require(walker == pawn and pawn.get_controller() == pc and pc.get_view_target() == pawn, "possession")
            state = pc.local_walk_state()
            require(state.local and state.solo and state.ready and not state.showcase and not state.first_person,
                    "walk-state")
            read = island.get_editor_property
            recipe = read("recipe")
            require(tuple(recipe.get_editor_property(k) for k in ("seed", "version", "radius", "relief"))
                    == RECIPE and pc.get_editor_property("sprint_speed") == 760, "world-or-speed")
            grass = read("grass")
            terrain = island.get_components_by_class(u.GenesisTerrain)
            require(grass and len(terrain) == 1, "terrain")
            stamp = (read("world_id").export_text(), read("authored_revision"), terrain[0].get_path_name(),
                     grass.get_path_name(), read("grass_cover"), read("meadow_range"), read("follow_grass_slope"),
                     read("grass_wind_clearance"), island.get_actor_transform().export_text())
            require(identity is None or identity == stamp, "rebuild")
            identity = stamp
            pos = pawn.get_actor_location()
            local = pos-island.get_actor_location()
            grounded = pawn.character_movement.is_moving_on_ground()
            census.sample(batches(grass, terrain[0].get_attach_parent()))
            if walk is None:
                require(grounded, "spawn-ground")
                walk = Walk(now, local.x, local.y)
                emit("START", dict(version=RECIPE[1], hz=60, legs=4, ticks_per_leg=LEG, range_m=read("meadow_range"),
                                   batches=census.initial, sprint_cm_s=760))
                pc.set_control_rotation(u.Rotator(roll=0., pitch=-6., yaw=0.))
                held = True
                send("Input.+key LeftShift")
                send("Input.+key W")
                return
            sample = island.sample_environment(pos)
            require(sample.valid, "floor")
            feet = pos.z-pawn.capsule_component.get_scaled_capsule_half_height()
            lens = gs.get_player_camera_manager(world, 0)
            gap = math.dist(xyz(lens.get_camera_location()), xyz(pos))
            require(math.isfinite(gap), "eye")
            walk.max_gap = max(walk.max_gap, gap)
            row = walk.advance(now, local.x, local.y, pawn.get_velocity().x, feet-sample.floor_z,
                               pawn.get_control_rotation().yaw, lens.get_camera_rotation().yaw,
                               lens.get_fov_angle(), grounded, state.sprinting)
            if row:
                emit("LEG", dict(row, batches=len(census.live), returns=census.returned, exact=census.exact))
                if walk.tick == TOTAL:
                    emit("RESULT", census.report())
                    census.validate()
                    return stop("PASS")
            pc.set_control_rotation(u.Rotator(roll=0., pitch=-6., yaw=180*((walk.tick//LEG) % 2)))
        except Exception as exc:
            reason = str(exc) if isinstance(exc, SurveyError) else type(exc).__name__
            if ending is None:
                stop("FAIL "+reason)
            else:
                result = "FAIL "+reason
                close()

    u.EditorPythonScripting.set_keep_python_script_alive(True)
    try:
        handle = u.register_slate_post_tick_callback(tick)
        level.editor_request_begin_play()
    except Exception:
        u.EditorPythonScripting.set_keep_python_script_alive(False)
        raise


if __name__ == "__main__":
    run()
