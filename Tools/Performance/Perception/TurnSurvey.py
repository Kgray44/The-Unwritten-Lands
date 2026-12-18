"""O11 standalone PIE census of populated Windward tiles. No assets or settings written.

Dedicated UnrealLease optimization or Core integration child, -ExecutePythonScript only. Bounds are
cached game-thread values. Ordered local transforms are reconstructed by HISM,
unlike PlantJournal's native pre-submission transforms. Bare keys, asynchronous
tree completion, pixel visibility, savings and exact placement inputs are unknown.
"""
import hashlib
import json
import math
import os
from pathlib import Path
import re
import struct
import time


PREFIX = "GENESIS_TURN "
PATH_PREFIX = "GENESIS_TURN_PATH "
MAP = "/Game/UnwrittenLands/Worlds/Maps/L_Windward"
RECIPE = (1166, 7, 512, 84)
OPTIONAL = {"-nosplash", "-nosound", "-nolivecoding", "-nop4", "-norestoreopenassets",
            "-nosourcecontrol", "-noautorecompile", "-nothrottling", "-discoverykeys",
            "-turnlegacy5", "-turnlens", "-turntrack", "-turnwork", "-turnproof", "-turndemand", "-nopause", "-stdout",
            "-fullstdoutlogoutput", "-meadowstock", "-meadowreuse"}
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
            and re.fullmatch(r"window-(optimization|core)-[0-9]+\.yield", p.name)):
        return p


def settings(command, script=None):
    """Closed editor argument set, including quoted Windows paths."""
    require(len(command) <= 8192 and not re.search(r"[\r\n\x00]", command), "command")
    seen = set()
    for token in re.findall(r'(?:[^"\s]|"[^"]*")+', command):
        if token.startswith('"') and token.endswith('"'):
            token = token[1:-1]
        key, _, value = token.partition("=")
        name = key.lower()
        require(name not in seen, "duplicate-flag")
        seen.add(name)
        if token.lower() in FLAGS or token.lower() in OPTIONAL or token.lower() == MAP.lower():
            continue
        if not name.startswith("-") and re.fullmatch(r'(?:[^"=]*[/\\])?unwrittenlands\.uproject', token.lower()):
            continue
        if value.startswith('"') and value.endswith('"'):
            value = value[1:-1]
        require(value and '"' not in value, "argument")
        if name == "-executepythonscript":
            require(re.fullmatch(r"(?i)(?:.+[/\\])?TurnSurvey\.py", value), "script")
            if script:
                require(os.path.normcase(os.path.abspath(value)) ==
                        os.path.normcase(os.path.abspath(script)), "script-path")
        elif name == "-abslog":
            require(value.lower().endswith(".log"), "log")
        else:
            require(name == "-modelcontextprotocolport" and re.fullmatch("[0-9]{1,5}", value)
                    and 1 <= int(value) <= 65535, "unexpected-argument")
    require(command.count('"') % 2 == 0 and "-executepythonscript" in seen
            and all(flag.split("=")[0] in seen for flag in FLAGS), "missing-flag")
    # An unattended standalone v7 run must not inherit an old BindingTest
    # remap of W or LeftShift. DiscoveryAudit gives PIE a fresh key folder.
    require("-discoverykeys" in seen or "-turnlegacy5" in seen, "binding-profile")
    require(not {"-turnlegacy5", "-turnlens"} <= seen, "legacy-lens")
    require("-turntrack" not in seen or "-turnlens" in seen, "track-needs-lens")
    require("-turnwork" not in seen or "-turntrack" in seen, "work-needs-track")
    switches = seen & {"-meadowstock", "-meadowreuse"}
    require(not switches or (len(switches)==1 and "-turnwork" in seen), "meadow-trial")
    require("-turnproof" not in seen or "-turnwork" in seen, "proof-needs-work")
    require("-turndemand" not in seen or ("-turnwork" in seen and "-turnproof" not in seen),
            "demand-needs-separate-work-run")
    return ((5 if "-turnlegacy5" in seen else RECIPE[1]), "-turnlens" in seen,
            "-turntrack" in seen, "-turnwork" in seen, "-turnproof" in seen, "-turndemand" in seen)


def profile(command, script=None):
    return settings(command, script)[0]


def unique(pairs):
    result = dict(pairs)
    require(len(result) == len(pairs), "duplicate-field")
    return result


def lease_token(record, revision):
    """Correlate running and released records without printing PIDs or timestamps."""
    require(isinstance(record, dict) and re.fullmatch("[0-9a-f]{40}", revision)
            and (record.get("owner"), record.get("job")) in (("optimization","o11-turn"), ("core","o11-integration"))
            and record.get("resource") == "Unreal heavy / GPU" and record.get("revision") == revision
            and all(type(record.get(k)) is int and 0 < record[k] < 2**32 for k in ("pid", "child"))
            and record["pid"] != record["child"], "lease-identity")
    stamps = [record.get(k) for k in ("started", "heartbeat", "expires")]
    require(all(type(x) in (int, float) and 0 < x < 1e11 for x in stamps)
            and stamps[0] <= stamps[1] and 149 <= stamps[2]-stamps[1] <= 151, "lease-clock")
    parts = [revision, record["pid"], record["child"], record["started"]]
    if record["owner"] == "core":
        parts.append("integration-only")
    return hashlib.sha256(json.dumps(parts).encode()).hexdigest()


def authorized(command, env, root, record, pid, parent, now):
    try:
        profile(command)
        lease_token(record, env.get("O11_TURN_REVISION", ""))
        if re.search(r"(?i)-meadow(stock|reuse)\b",command) and record["owner"] != "core":
            return False
    except SurveyError:
        return False
    signal = signal_path(env, root)
    return bool(signal and signal.name.startswith("window-"+record["owner"]+"-") and record.get("outcome") == "running"
                and record["pid"] == parent and record["child"] == pid
                and record["heartbeat"] <= now < record["expires"]
                and not {"finished", "contended", "code", "childCode"}.intersection(record))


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

    def sample(self, entries, boxes=None):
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
            usable = min(*xyz(half), radius) > 0
            if boxes is not None:
                boxes.append(((key,path), count, xyz(origin), xyz(half) if usable else None))
            if usable:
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


class Projection:
    """Guarded side planes through the eye. Do not assume near or far clip."""
    def __init__(self, size, eye, yaw, planes):
        self.size, self.eye, self.yaw = size, eye, yaw
        self.planes = tuple((*p, *(abs(v) for v in p)) for p in planes)

    def classify(self, origin, half, pad):
        if half is None:
            return "unknown"
        x, y, z = origin[0]-self.eye[0], origin[1]-self.eye[1], origin[2]-self.eye[2]
        dx, dy, dz = half[0]+pad, half[1]+pad, half[2]+pad
        for a,b,c,i,j,k in self.planes:
            if a*x+b*y+c*z+i*dx+j*dy+k*dz < -1.e-4:
                return "outside"
        return "potential"


def calibrate(u, pc, lens):
    """Use the same measured perspective as FootSurvey, including camera roll.

    Work in world centimetres. Include one extra pixel around the full viewport.
    The controller mapping cannot establish raster or render-thread visibility.
    """
    eye = xyz(lens.get_camera_location())
    rotation = lens.get_camera_rotation()
    require(all(map(math.isfinite, (*eye, rotation.pitch, rotation.yaw))), "camera-pose")
    p, a = math.radians(rotation.pitch), math.radians(rotation.yaw)
    cp, sp, ca, sa = math.cos(p), math.sin(p), math.cos(a), math.sin(a)
    front, right, up = (cp*ca, cp*sa, sp), (-sa, ca, 0.), (-sp*ca, -sp*sa, cp)
    width, height = pc.get_viewport_size()
    require(all(type(v) is int and 0 < v <= 32768 for v in (width,height)), "viewport")

    def screen(d, x, y):
        point = u.Vector(*(e+d*f+x*r+y*t for e,f,r,t in zip(eye, front, right, up)))
        hit = u.GameplayStatics.project_world_to_screen(pc, point, False)
        require(hit is not None and math.isfinite(hit.x) and math.isfinite(hit.y), "projection")
        return hit.x, hit.y

    cx, cy = screen(200., 0., 0.)
    rx, ry = screen(200., 20., 0.)
    ux, uy = screen(200., 0., 20.)
    rx, ry, ux, uy = (10.*v for v in (rx-cx, ry-cy, ux-cx, uy-cy))
    require(0 < cx < width and 0 < cy < height and rx*uy-ry*ux < -1.
            and max(map(abs, (rx, ry, ux, uy))) < 1.e6, "lens-basis")
    for d,x,y in ((400., -32., 24.), (650., 52., -78.)):
        expected = (cx+(rx*x+ux*y)/d, cy+(ry*x+uy*y)/d)
        require(math.dist(screen(d,x,y), expected) < .1, "perspective")

    def plane(depth, horizontal, vertical):
        v = tuple(depth*f+horizontal*r+vertical*t for f,r,t in zip(front,right,up))
        length = math.hypot(*v)
        return tuple(q/length for q in v)

    planes = (front, plane(cx+1., rx, ux), plane(width-cx+1., -rx, -ux),
              plane(cy+1., ry, uy), plane(height-cy+1., -ry, -uy))
    return Projection((width,height), eye, rotation.yaw, planes)


def stock_pad(grass, read):
    assets = "/Game/UnwrittenLands/Environment/"
    material = read("grass_override")
    pad = read("grass_wind_clearance")
    require(grass.get_path_name() == assets+"SM_Marram.SM_Marram" and material
            and material.get_path_name() == assets+"M_StoneGrass.M_StoneGrass"
            and 0 <= pad <= 150, "grass-profile")
    # FitGrass and M_StoneGrass allow up to 43 cm of displacement.
    return max(43., pad)


class LensSurvey:
    """One resident set across each cut, no UObject references or frame log."""
    def __init__(self):
        self.profile = self.pending = None
        self.costs = []
        self.cuts = []
        self.counts = {k: [0,0] for k in ("potential", "outside", "unknown")}

    def observe(self, u, pc, lens, pad, tick, boxes):
        start = time.perf_counter_ns()
        view = calibrate(u, pc, lens)
        profile = (*view.size, pad)
        require(self.profile is None or self.profile == profile, "lens-profile")
        self.profile = profile
        before_cut = 0 < tick < TOTAL and tick % LEG == 0
        snapshot = {} if before_cut or self.pending is not None else None
        for key, count, origin, half in boxes:
            status = view.classify(origin, half, pad)
            pair = self.counts[status]
            pair[0] += 1
            pair[1] += count
            if snapshot is not None:
                snapshot[key] = (status, count)
        if before_cut:
            self.pending = snapshot
        elif self.pending is not None:
            # A path absent even for one unsettled tick is a fresh arrival.
            for key in self.pending.keys()-snapshot.keys():
                del self.pending[key]
            if yaw_error(view.yaw, 180*((tick-1)//LEG % 2)) <= 2:
                current = {k: n for k,(s,n) in snapshot.items() if s == "potential"}
                def pair(keys):
                    return [len(keys), sum(current[k] for k in keys)]
                revealed = [k for k in current if k in self.pending and self.pending[k][0] == "outside"]
                self.cuts.append(dict(tick=tick, live=len(snapshot), retained=len(self.pending),
                                      potential=pair(current), revealed=pair(revealed),
                                      arrived=pair(current.keys()-self.pending.keys())))
                self.pending = None
        self.costs.append(time.perf_counter_ns()-start)
        return view

    def report(self):
        require(len(self.costs) == TOTAL+1 and len(self.cuts) == TOTAL//LEG-1
                and self.pending is None and min(self.costs) > 0, "lens-coverage")
        width, height, pad = self.profile
        return dict(width=width, height=height, pad_cm=pad, **self.counts, cuts=self.cuts,
                    total_ns=sum(self.costs), max_ns=max(self.costs),
                    p95_ns=sorted(self.costs)[math.ceil(.95*len(self.costs))-1])


class RouteTrack:
    """Optional local eye and populated-key deltas for post-run replay.

    Keep the log out of the measured walk. Only emit after both keys lift.
    Bound retained ASCII and reject a replacement the set trace cannot show.
    """
    def __init__(self):
        self.previous = set()
        self.rows = []
        self.size = 0
        self.populations = hashlib.sha256()

    def append(self, tick, view, transform, keys, observed=None):
        q = transform.rotation
        require(xyz(transform.scale3d) == (1.,1.,1.) and xyz(q) == (0.,0.,0.) and abs(q.w) == 1.,
                "route-axes")
        x = view.eye[0]-transform.translation.x
        y = view.eye[1]-transform.translation.y
        require(tick == len(self.rows) <= TOTAL and max(abs(x), abs(y)) <= 20000., "route-eye")

        def code(key):
            i, j = key
            require(max(abs(i), abs(j)) <= 50, "route-tile")
            return 1+(i+50)*101+(j+50)

        added = keys-self.previous
        require(not tick or len(added) <= 4, "route-burst")
        if observed is not None and added:
            # Independently bind native arrays to HISM counts on first sight.
            for key, count, _ in sorted(observed.values()):
                if key in added:
                    self.populations.update(struct.pack("<III", tick, code(key), count))
        changes = sorted([-code(k) for k in self.previous-keys]+[code(k) for k in added])
        row = [tick, round(x,2), round(y,2), round(math.remainder(view.yaw,360.),5), changes]
        encoded = json.dumps(row, separators=(",",":"), allow_nan=False)
        self.size += len(encoded)+1
        require(len(encoded) <= 1600 and self.size <= 192*1024, "route-limit")
        self.rows.append(encoded)
        self.previous = keys  # the census replaces its set on every call

    def chunks(self):
        output = []
        pending = []
        size = 0
        for row in self.rows:
            if size+len(row)+1 > 1700:
                output.append("["+",".join(pending)+"]")
                pending, size = [], 0
            pending.append(row)
            size += len(row)+1
        if pending:
            output.append("["+",".join(pending)+"]")
        require(0 < len(output) <= 256, "route-chunks")
        return output


def path_digest(chunks):
    return hashlib.sha256("\n".join(chunks).encode("ascii")).hexdigest()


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



def source_token(path):
    # __file__ is only installed while Unreal executes the initial script body.
    with Path(path).open("rb") as stream:
        raw = stream.read(65537)
    require(0 < len(raw) <= 65536, "script-size")
    return hashlib.sha256(raw.replace(b"\r\n", b"\n")).hexdigest()


def run():
    import unreal as u
    from GenesisPlayer import ROOT, player_launched

    signal = signal_path(os.environ, ROOT)
    command = u.SystemLibrary.get_command_line()

    version, measure, track, work, proof, demand = settings(command, __file__)
    source = source_token(__file__)
    token = None

    def verify():
        nonlocal token
        require(signal, "lease-path")
        with signal.with_suffix(".json").open("rb") as stream:
            raw = stream.read(4097)
        require(0 < len(raw) <= 4096, "lease-size")
        record = json.loads(raw, object_pairs_hook=unique)
        require(authorized(command, os.environ, ROOT, record, os.getpid(), os.getppid(), time.time()), "lease")
        current = lease_token(record, os.environ["O11_TURN_REVISION"])
        require(token is None or current == token, "lease-changed")
        token = current

    def emit(label, values):
        u.log(PREFIX+label+" "+json.dumps(values, sort_keys=True, allow_nan=False))

    verify()
    level = u.get_editor_subsystem(u.LevelEditorSubsystem)
    editor = u.get_editor_subsystem(u.UnrealEditorSubsystem)
    gs = u.GameplayStatics
    require(not level.is_in_play_in_editor() and not editor.get_game_world(), "existing-session")
    original_world = editor.get_editor_world()
    require(original_world and original_world.get_path_name() == MAP+".L_Windward", "editor-map")
    originals = gs.get_all_actors_of_class(original_world, u.Island)
    require(len(originals) == 1 and originals[0].get_editor_property("new_world_version") == version,
            "editor-recipe")
    if player_launched() or signal.is_file():
        u.log("GENESIS_REVIEW YIELD player")
        u.log(PREFIX+"DEFER player")
        return

    census = Census()
    observer = LensSurvey() if measure else None
    route = RouteTrack() if track else None
    deadline = time.monotonic()+120
    check_at = 0.
    ending = result = walk = world = pawn = pc = island = identity = last = None
    held = releasing = False
    keys = []
    for name in ("W", "LeftShift"):
        key = u.Key()
        key.set_editor_property("key_name", name)
        keys.append(key)

    def send(cmd):
        u.SystemLibrary.execute_console_command(world, cmd, pc)

    def release():
        nonlocal held
        if held:
            held = False
            failed = False
            for key in ("W", "LeftShift"):
                try:
                    send("Input.-key "+key)
                except Exception:
                    failed = True
            require(not failed, "release")

    def stop(status):
        nonlocal result, ending
        result = status
        ending = time.monotonic()+10
        try:
            release()
        except SurveyError:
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
        nonlocal held, releasing, check_at, walk, world, pawn, pc, island, identity, last, result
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
                require(gs.get_current_level_name(world, True) == "L_Windward", "game-map")
                islands = gs.get_all_actors_of_class(world, u.Island)
                require(len(islands) == 1, "island-count")
                island = islands[0]
            require(tuple(u.EditorLevelLibrary.get_pie_worlds(True)) == (world,)
                    and not gs.get_player_controller(world, 1), "multiple-players")
            require(walker == pawn and pawn.get_controller() == pc and pc.get_view_target() == pawn, "possession")
            state = pc.local_walk_state()
            require(state.local and state.solo and state.ready and not state.showcase and not state.first_person,
                    "walk-state")
            read = island.get_editor_property
            recipe = read("recipe")
            require(tuple(recipe.get_editor_property(k) for k in ("seed", "version", "radius", "relief"))
                    == (RECIPE[0], version, *RECIPE[2:]) and read("new_world_version") == version
                    and read("meadow_range") == 48 and pc.get_editor_property("sprint_speed") == 760,
                    "world-or-speed")
            grass = read("grass")
            terrain = island.get_components_by_class(u.GenesisTerrain)
            # Both Surface and the grass HISM attach to Land, the actor root.
            require(grass and len(terrain) == 1 and terrain[0].get_owner() == island
                    and terrain[0].get_attach_parent() == island.root_component, "terrain")
            transform = island.get_actor_transform()
            stamp = (read("world_id").export_text(), read("authored_revision"), terrain[0].get_path_name(),
                     grass.get_path_name(), read("grass_cover"), read("meadow_range"), read("follow_grass_slope"),
                     read("grass_wind_clearance"), transform.export_text())
            require(identity is None or identity == stamp, "rebuild")
            identity = stamp
            down = tuple(pc.is_input_key_down(k) for k in keys)
            if releasing:
                # Observe a later game tick, outside the fixed census. The
                # console command itself returns no acknowledgement.
                elapsed = (now-walk.start)*60-TOTAL
                require(1 <= round(elapsed) <= 6 and abs(elapsed-round(elapsed)) < .02, "release-timeout")
                if any(down) or state.sprinting:
                    return
                if track:
                    for chunk in route.chunks():
                        u.log(PATH_PREFIX+chunk)
                emit("RELEASE", dict(ticks=round(elapsed), w=False, shift=False, sprint=False))
                return stop("PASS")
            pos = pawn.get_actor_location()
            local = pos-island.get_actor_location()
            grounded = pawn.character_movement.is_moving_on_ground()
            boxes = [] if measure else None
            census.sample(batches(grass, terrain[0].get_attach_parent()), boxes)
            if walk is not None or measure:
                lens = gs.get_player_camera_manager(world, 0)
            if measure:
                view = observer.observe(u, pc, lens, stock_pad(grass, read), census.samples-1, boxes)
                if track:
                    require(census.replaced == 0, "route-replaced")
                    route.append(census.samples-1, view, transform, census.live_keys, census.live if work else None)
            if walk is None:
                require(grounded and not any(down) and not state.sprinting, "spawn-ground")
                walk = Walk(now, local.x, local.y)
                start = dict(version=version, hz=60, legs=TOTAL//LEG, ticks_per_leg=LEG, range_m=48,
                             batches=census.initial, sprint_cm_s=760, lease=token, source=source)
                if work:
                    start["game_s"] = now
                if proof:
                    start["proof"] = True
                if demand:
                    start["demand"] = True
                emit("START", start)
                pc.set_control_rotation(u.Rotator(roll=0., pitch=-6., yaw=0.))
                held = True
                send("Input.+key LeftShift")
                send("Input.+key W")
                return
            if walk.tick >= 6:
                require(all(down), "lost-input")
            sample = island.sample_environment(pos)
            require(sample.valid, "floor")
            feet = pos.z-pawn.capsule_component.get_scaled_capsule_half_height()
            gap = math.dist(xyz(lens.get_camera_location()), xyz(pos))
            require(math.isfinite(gap), "eye")
            walk.max_gap = max(walk.max_gap, gap)
            row = walk.advance(now, local.x, local.y, pawn.get_velocity().x, feet-sample.floor_z,
                               pawn.get_control_rotation().yaw, lens.get_camera_rotation().yaw,
                               lens.get_fov_angle(), grounded, state.sprinting)
            if row:
                emit("LEG", dict(row, batches=len(census.live), returns=census.returned, exact=census.exact))
                if walk.tick == TOTAL:
                    census.validate()
                    report = census.report()
                    if measure:
                        report["lens"] = observer.report()
                    if track:
                        report["path_sha256"] = path_digest(route.chunks())
                    if work:
                        report["populations_sha256"] = route.populations.hexdigest()
                    emit("RESULT", report)
                    release()
                    releasing = True
                    return
            pc.set_control_rotation(u.Rotator(roll=0., pitch=-6., yaw=180*((walk.tick//LEG) % 2)))
        except Exception as exc:
            reason = str(exc) if isinstance(exc, SurveyError) else type(exc).__name__
            if ending is None:
                stop("FAIL "+reason)
            else:
                result = "FAIL "+reason
                close()

    # UE 5.9 duplicates the settings. Never mutate the editor defaults.
    play_settings = level.get_play_settings()
    for key, value in (("play_net_mode", u.PlayNetMode.PIE_STANDALONE), ("run_under_one_process", True),
                       ("play_number_of_clients", 1), ("launch_separate_server", False)):
        play_settings.set_editor_property(key, value)
    u.EditorPythonScripting.set_keep_python_script_alive(True)
    handle = None
    try:
        handle = u.register_slate_post_tick_callback(tick)
        level.editor_request_begin_play_with_settings(play_settings)
    except Exception:
        try:
            if handle is not None:
                u.unregister_slate_post_tick_callback(handle)
        finally:
            u.EditorPythonScripting.set_keep_python_script_alive(False)
        raise


if __name__ == "__main__":
    run()
