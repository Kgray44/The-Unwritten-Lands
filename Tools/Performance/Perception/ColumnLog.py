"""Dry Windward v7 reader for 082/083, 086/087 waterline and 089 boundary controls.

The five settlements are spawn, rock, high, side and high-return. ROOTS
reports populated arrivals, never retirements, residency or visible pixels.
A view is the measured shot-time viewport calibration, not the raster layout.
"""
from collections import Counter
from hashlib import sha256
import re

from . import FoamPair as Pair, FordReturn as Ford, Sleeve, Windward
from .FordReturn import require


COMMAND = (Ford.COMMAND.replace("py CreekReview", "LevelEditor.ToggleImmersive,py CreekReview")
           .replace("-MeadowAudit", "-RenderOffscreen -MeadowAudit")
           .replace("-FleckShower", "-FleckTurn -FleckSteps -FleckProjection"))
WATER = ("ShadersSupportVSMFiltering", "VSMFiltering", "Reflection")
NATIVE = COMMAND.replace(",py CreekReview", "".join(",r.Water.SingleLayer."+k for k in WATER)+",py CreekReview")
RECIPE = "RILL recipe (1166, 512.0, 84.0, 7)"
WATCH = re.compile(r"GENESIS_(?:ROOTS|GRASS_FIT|MEADOW|CUT_ADD|FOAM_BATCH|FOAM_VIEW|FLECK_WEATHER|"
                   r"RILL recipe|ISLAND|DRAINAGE|FORD|CONTACT_SURVEY)\b|Tracing Screenshot")
FIELDS = "x y z pitch yaw fov width height cx cy rx ry ux uy".split()
DEC = r"(-?\d{1,5}\.\d{5})"
VIEW = re.compile(Pair.VIEW.pattern.replace("control=([01])", "control=0 hidden=0")
                  + r" width=(\d{1,5}) height=(\d{1,5})" + "".join(" "+k+"="+DEC for k in FIELDS[8:]))
POSE = ((-114., -1955., 1053.225, -41.563, 21.801),
        (-561.938, -1828.258, 1123.165, -65.439, 137.386),
        (-521.938, -1782.258, 966.165, -29.369, 168.690))
EYES = ((-325, 0), (-114, -1955), (-562, -1828), (-522, -1782), (-562, -1828))
# These archived runs share five survey checkpoints. Counts qualify the
# inputs only. Never use these to invent a missing key, population or view.
# (new ROOTS, their population, selective GRASS_FIT, settled batches, patches)
CHECKPOINTS = ((48, 3952, 31, 48, 3952), (11, 796, 7, 56, 4542), (19, 1772, 16, 60, 5236),
               (3, 400, 1, 58, 5246), (0, 0, 0, 58, 5246))
VIEWS = (0, 3, 4, 3, 4)


def _dry_command(text):
    Sleeve.check(text)
    raw, = re.findall(r"LogInit: Command Line: (.*)", text)
    command, ports = re.subn(r"(?<=-ModelContextProtocolPort=)\d+", "PORT", raw)
    require(ports == 1 and "GENESIS_FOAM_STEP " in text
            and not any(k in text for k in ("Fleck water mismatch", "GENESIS_PAIR ", "GENESIS_LEG_CONTROL",
                                           "GENESIS_FOAM_CONTROL", "GENESIS_FLECK_WEATHER")), "dry control")
    return command


def session(text):
    command = _dry_command(text)
    require(command in (COMMAND, NATIVE), "dry control")
    native = command == NATIVE
    readings = re.findall(r'\]r\.Water\.SingleLayer\.(\w+) = "([^"]+)"', text)
    require(readings == ([(k, "1") for k in WATER] if native else []), "water control")
    return (*_world(text), native)


def _world(text):
    lines = text.splitlines()
    markers = ("LogPlayLevel: Creating play world package:", "LogWorld: Bringing World ",
               "PIE: Play in editor total start time ", "GENESIS_RILL recipe ",
               "GENESIS_CONTACT_SURVEY PASS", "LogWorld: BeginTearingDown for ",
               "LogExit: Exiting.", "Log file closed,")
    indices = []
    for marker in markers:
        index, = (i for i, line in enumerate(lines) if marker in line)
        indices.append(index)
    create, world, start, recipe, passed, end, _, close = indices
    require(indices == sorted(indices) and close == len(lines)-1 and
            all(re.search(re.escape(Ford.WORLD)+r"\b", lines[i]) for i in (create, world, end)), "PIE world")
    preview, play = (i for i, line in enumerate(lines) if "GENESIS_ISLAND " in line)
    first, second = (i for i, line in enumerate(lines) if "GENESIS_DRAINAGE " in line)
    require(first < preview < create < world < second < play < start, "PIE order")
    for frame, drainage, island in ((0, first, preview), (1, second, play)):
        for i, prefix in ((drainage, "DRAINAGE version=7 "), (island, "ISLAND digest=84a44bd3 vertices=66049 ")):
            row = Sleeve.ROW.fullmatch(lines[i])
            require(row and int(row[1]) == frame and row[2] == "LogTemp: Display"
                    and row[3].startswith(prefix), "island identity")
    # Ignore only actual frame-zero preview placements. Never carry their keys into PIE.
    for i, line in enumerate(lines):
        if start <= i < end or i in (first, second, preview, play) or not WATCH.search(line):
            continue
        row = Sleeve.ROW.fullmatch(line)
        require(first < i < preview and row and int(row[1]) == 0 and row[2] == "LogTemp: Display"
                and (Ford.ROOT.fullmatch(row[3]) or Ford.FIT.fullmatch(row[3])), "work outside PIE")
    return lines[start:end], recipe-start, passed-start


# Exact archive match for 086 Rim, 086 Edge and 087 Wade. Omit wall clock
# prefixes. The field history cannot identify the material or binary revision.
RIM = "585fb7658f220c987e92ace625807859dd3f89e1f861e19594d0cc5b29fc709b"
SETTLED = ((99,147,333,663,783), (81,141,333,663,783), (99,147,345,663,783))


# Match this single recorded control only. The same settlements, viewport,
# foam history and material packing appear in earlier waterline runs.
GRID = "FLOW_AUDIT wet=28566 reversed=0 peak_cm_s=1.10919"
BOUNDARY = ("CURRENT_BOUNDARY samples=28566 covered=48 moving_before=17 rims=20 "
            "peak_before_cm_s=47.88453 peak_after_cm_s=0.00000 error_cm_s=0.00000000 failures=0")


def check_boundary(lines, start):
    grid, = (i for i,line in enumerate(lines) if "GENESIS_FLOW_AUDIT" in line.upper())
    edge, = (i for i,line in enumerate(lines) if "GENESIS_CURRENT_BOUNDARY" in line.upper())
    create, = (i for i,line in enumerate(lines) if "LogPlayLevel: Creating play world package:" in line)
    _, play = (i for i,line in enumerate(lines) if "GENESIS_DRAINAGE " in line)
    require(create < grid and grid+1 == edge and edge < play < start, "current order")
    for i, expected in ((grid,GRID),(edge,BOUNDARY)):
        row = Sleeve.ROW.fullmatch(lines[i])
        require(row and int(row[1]) == 1 and row[2] == "LogTemp: Display" and row[3] == expected,
                "089 current boundary")


def check_waterline(text, *, boundary=False):
    lines = text.splitlines()
    start, = (i for i,v in enumerate(lines) if "PIE: Play in editor total start time " in v)
    end, = (i for i,v in enumerate(lines) if "LogWorld: BeginTearingDown for " in v)
    if boundary:
        check_boundary(lines, start)
    else:
        require("GENESIS_CURRENT_BOUNDARY" not in text.upper(), "unexpected current boundary")
    build, rims, settled = [], [], []
    stamp = None
    for i, line in enumerate(lines):
        if Windward.TAG.search(line):
            row = Sleeve.ROW.fullmatch(line)
            frame, offset = divmod(len(build), len(Windward.WATERLINE))
            require(i < start and frame < 2 and row and row[2] == "LogTemp: Display"
                    and int(row[1]) == frame and re.fullmatch(Windward.WATERLINE[offset], row[3]),
                    "waterline build")
            build.append(frame)
        if "GENESIS_MEADOW " in line:
            row = Sleeve.ROW.fullmatch(line)
            require(row and start < i < end, "inventory record")
            settled.append(int(row[1]))
        if "GENESIS_FOAM_BATCH " in line:
            stamp = Sleeve.ROW.fullmatch(line)
            require(stamp and Ford.BATCH.fullmatch(stamp[3]), "invalid batch")
        if "GENESIS_FOAM_RIM" in line.upper():
            row = Sleeve.ROW.fullmatch(line)
            require(start < i < end and row and row[2] == "LogTemp: Display" and stamp
                    and stamp[1] == row[1] and row[3].startswith("FOAM_RIM "+stamp[3].split()[1]+" "),
                    "waterline clock")
            rims.append("GENESIS_"+row[3])
            stamp = None
    require(len(build) == 2*len(Windward.WATERLINE) and len(rims) == 2715
            and sha256("\n".join(rims).encode()).hexdigest() == RIM
            and (tuple(settled) == SETTLED[0] if boundary else tuple(settled) in SETTLED), "waterline archive")
    return tuple(settled)


def calibration(body, tick, stamp, phase, prior):
    m = VIEW.fullmatch(body)
    require(m and m[1] == Ford.VIEWS.get(tick) and m[2] == stamp, "projection event")
    values = tuple(map(float, m.groups()[2:]))
    site = (None, 0, 1, 2, 1)[phase]
    require(site is not None and values[5:8] == (90., 2048., 1280.), "viewport")
    # The single-player projection has a central principal point and a
    # measured ±1137.778 px focal basis. Retain printed subpixel terms.
    target = (*POSE[site], 90., 2048., 1280., 1024., 640., 1137.778, 0., 0., -1137.778)
    require(all(abs(a-b) < .001 for a, b in zip(values, target, strict=True))
            and prior.setdefault(site, values) == values, "pose or projection drift")
    return dict(zip(FIELDS, values, strict=True), t=float(stamp), action=m[1])


def parse(text, waterline=False, *, boundary=False):
    """Return five ordered settlement dicts. Reject mixed, partial and unrelated captures."""
    require(len(text) <= Ford.LIMIT, "oversized")
    require(type(boundary) is bool and type(waterline) is bool and (not boundary or waterline)
            and len(re.findall("GENESIS_CURRENT_BOUNDARY",text,re.I)) == int(boundary), "boundary arm")
    require(not re.search(r"GENESIS_(?:WAKE_TRIAL|LIMB_SLOPE)", text, re.I)
            and len(re.findall("GENESIS_CHANNEL_ROCK", text, re.I)) == (2 if waterline else 0),
            "waterline arm")
    if waterline:
        text = text.replace("\r\n", "\n")
        data, begin, finish, stock = session(text)
        require(stock, "waterline command")
        frames = check_waterline(text, boundary=boundary)
        groups, _ = _records(data, begin, finish, frames, {})
        return groups
    require(not re.search("GENESIS_FOAM_RIM", text, re.I), "waterline arm")
    lines, recipe, passed, native = session(text.replace("\r\n", "\n"))
    frames = (99, 147 if native else 141, 345, 663, 783)
    # 082 prints [322] for both 5.33333 and 5.35000 s.
    groups, _ = _records(lines, recipe, passed, frames, {} if native else {320: 322})
    return groups


def _records(lines, recipe, passed, frames, delayed):
    groups, added, seen, lenses, slots = [], {}, set(), {}, []
    burst = Counter()
    tick, actions, shots, fits = 120, [], [], 0
    stamp = pending = previous_root = None
    summary = False

    def prefix(t):
        # Require separate 60 Hz timestamps even for coincident log prefixes.
        return delayed.get(t, (t+1) % 1000)

    for i, line in enumerate(lines):
        if not WATCH.search(line):
            continue
        row = Pair.ROW.fullmatch(line)
        require(row, "frame prefix")
        frame, body = int(row[1]), row[2]
        if trace := Pair.TRACE.fullmatch(body):
            number, width, height = map(int, trace.groups())
            require(pending == tick-1 and frame == prefix(tick) and (width, height) == (2048, 1280)
                    and (not shots or number == shots[-1]+1), "unmatched screenshot receipt")
            shots.append(number)
            pending = None
            continue
        row = Sleeve.ROW.fullmatch(line)
        require(row, "event format")
        event = row[3]
        python = event.startswith(("FORD ", "FOAM_VIEW ", "RILL recipe ", "CONTACT_SURVEY "))
        require(row[2] == ("LogPython" if python else "LogTemp: Display"), "event producer")
        if i == recipe:
            require(event == RECIPE and frame == 121 and len(groups) == 1 and tick == 120, "recipe")
        elif batch := Ford.BATCH.fullmatch(event):
            tick += 1
            stamp, wet, probes = batch.groups()
            require(i > recipe and (i > passed) == (tick == 3931) and tick <= 3931
                    and frame == prefix(tick) and abs(float(stamp)*60-tick) < .001
                    and wet == "0.000000" and 1 <= int(probes) <= 104
                    and (pending is None or pending == tick-1), "batch clock or dry control")
        elif i == passed:
            require(summary and tick == 3930 and frame == prefix(tick) and event == "CONTACT_SURVEY PASS", "pass")
        elif action := Pair.EVENT.fullmatch(body):
            name, elapsed, legs, speed = action.groups()
            expected = {"+D": 237.5, "turn": 430., "-D": 430., "-W": 430.}.get(name, 0.)
            require(frame == prefix(tick) and abs(float(elapsed)*60-(tick-120)) < .004
                    and int(legs) == (0 if name in ("rock", "ford", "dry") else 2)
                    and float(speed) == expected, "ford action")
            actions.append((name, tick-120))
        elif event.startswith("FORD continuous="):
            require(not summary and i < passed and actions == list(Pair.FULL) and tick == 3930
                    and frame == prefix(tick) and event == "FORD continuous=3574 peak_rad=0.168335", "phase")
            summary = True
        elif event.startswith("FOAM_VIEW "):
            require(groups and pending is None and tick in Ford.VIEWS and frame == prefix(tick)
                    and actions and actions[-1] == (Ford.VIEWS[tick], tick-120), "lens order")
            groups[-1]["views"].append(calibration(body, tick, stamp, len(groups)-1, lenses))
            pending = tick
        else:
            phase = len(groups)
            require(phase < 5 and ((phase == 0 and i < recipe and (frame == 2 or frame in range(9, frames[0]+1, 6)))
                    or (phase > 0 and frame == prefix(tick+1) and
                        tick in range((121, 295, 661, 781)[phase-1], frames[phase]-1, 6))), "placement clock")
            if meadow := Ford.MEADOW.fullmatch(event):
                x, y, tiles, batches, patches = map(int, meadow.groups())
                require(frame == frames[phase] and (x, y) == EYES[phase] and tiles == batches
                        and (len(added), sum(added.values()), fits, batches, patches) == CHECKPOINTS[phase],
                        "settlement")
                groups.append(dict(frame=frame, eye=(x, y), totals=(tiles, batches, patches),
                                   added=added, slots=tuple(slots), views=[]))
                added, fits, slots = {}, 0, []
                continue
            root = Ford.ROOT.fullmatch(event)
            entry = root or Ford.FIT.fullmatch(event)
            require(entry, "unexpected placement")
            x, y, n, a, b = map(int, entry.groups()[:5])
            key = x, y
            if root:
                burst[frame] += 1
                require(key not in seen and b <= a <= n and 1 <= n <= 1440 and burst[frame] <= 4
                        and max(abs(x), abs(y)) <= 42,
                        "invalid tile")
                previous_root = (i, frame, key, n)
                added[key] = n
                if phase:  # the first FOAM_BATCH follows the initial settlement
                    slots.append(tick+1)
                seen.add(key)
            else:
                require(previous_root == (i-1, frame, key, n) and a+int(entry[6]) <= n and a+b+int(entry[6]) > 0
                        and float(entry[7]) > 0, "unmatched placement")
                fits += 1
    require(tick == 3931 and not added and pending is None and len(shots) == len(Ford.VIEWS)
            and tuple(len(g["views"]) for g in groups) == VIEWS, "incomplete run")
    return groups, shots
