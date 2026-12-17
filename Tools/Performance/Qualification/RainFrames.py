"""Reconcile the 063 CPU rain accumulators with sparse world-specific receipts."""
import math
import re

from Tools import FrameAudit


FIELDS = ("GenesisRainPrepareMs", "GenesisRainSubmitMs", "GenesisRainRebuilds")
ROLES = {0: "standalone", 2: "host", 3: "peer"}
PREFIX = r"^\[[\d.:-]+\]\[\s*(\d{1,3})\]"
EVENT = re.compile(PREFIX + r"LogTemp: Display: GENESIS_RAIN_FRAME frame=(\d{1,19}) mode=([023]) "
                   r"sample=(\d{1,9}) quads=(\d{1,4}) old_capacity=(\d{1,4}) capacity=(\d{1,4}) "
                   r"prepare_ms=(\d{1,7}\.\d{4}) submit_ms=(\d{1,7}\.\d{4}) total_ms=(\d{1,7}\.\d{4})$", re.M)
START = re.compile(PREFIX+r"LogCsvProfiler: Display: Capture started\. CSV ID: [A-F0-9]{32}$", re.M)
STOP = re.compile(PREFIX+r'LogCsvProfiler: Display: CSVEvent "Cmd: CsvProfile STOP" \[Frame (\d+)\]$', re.M)


def require(ok):
    if not ok:
        raise ValueError("Inconsistent rain frame evidence")


def stats(values):
    if not values:
        return None
    return dict(**FrameAudit.summary(values), mean=math.fsum(values)/len(values))


TRIALS = ("control", "below", "fade", "both")
TAGS = {0: "Solo", 2: "Host", 3: "Peer"}
MEASURES = ("Updates", "Floors", "Quads", "PrepareMs", "SubmitMs")


def by_world(header, rows, expected, trial, data, events, initial):
    columns = {mode: ["GenesisRain"+TAGS[mode]+key for key in MEASURES] for mode in sorted(expected)}
    names = ["GenesisRainTrial"]+[name for group in columns.values() for name in group]
    extra = [key for key in header if key.startswith("GenesisRain") and key not in FIELDS]
    if trial is None:
        require(not extra)
        return None
    require(trial in TRIALS and sorted(extra) == sorted(names))
    arm = 1+TRIALS.index(trial)
    code = header.index(names[0])
    indices = {mode: [header.index(k) for k in group] for mode, group in columns.items()}
    worlds = {mode: [] for mode in columns}
    activity = []
    for i, row in enumerate(rows):
        require(len(row) == len(header))
        prep, submit, builds, _ = data[i]
        require(float(row[code]) == (arm if prep else 0))
        p = s = 0.
        count = 0
        for mode, group in indices.items():
            values = [float(row[j]) for j in group]
            require(all(math.isfinite(v) and v >= 0 for v in values))
            on, floors, quads, a, b = values
            require(on in (0, 1) and floors.is_integer() and floors <= 7200
                    and quads.is_integer() and quads <= 7648)
            require((a > 0 and b > 0) if on else not any(values))
            worlds[mode].append((int(on), int(floors), int(quads), a, b))
            count += int(on)
            p += a
            s += b
        require(builds <= count and bool(count) == bool(prep))
        require(abs(p-prep) <= .00021 and abs(s-submit) <= .00021)
        activity.append(count)
    stamps = {(event["role"], event["raw"]): event for event in events if event["raw"] is not None}
    for mode, updates in worlds.items():
        capacity = initial.get(mode, 0)
        # A world already wet at CSV start can have unlogged earlier updates.
        offset = None if capacity else 0
        samples = 0
        for i, (on, _, quads, a, b) in enumerate(updates):
            samples += on
            event = stamps.get((ROLES[mode], i))
            if event:
                require(on and quads == event["quads"] and abs(a-event["prepare_ms"]) <= .00011
                        and abs(b-event["submit_ms"]) <= .00011)
                if offset is None:
                    offset = event["sample"]-samples
                    require(offset >= 1)
                require(event["sample"] == offset+samples and event["old"] == capacity)
                capacity = event["capacity"]
            else:
                # Both components are rounded to four decimal places.
                require(a+b <= 4.00011)
            require(not on or 0 < capacity and quads <= capacity)

    def summarize(updates):
        active = [v for v in updates[5:-5] if v[0]]
        require(active)
        return dict(updates=len(active), floors=sum(v[1] for v in active), quads=sum(v[2] for v in active),
                    floors_per_update=stats([v[1] for v in active]), quads_per_update=stats([v[2] for v in active]),
                    prepare_ms=stats([v[3] for v in active]), submit_ms=stats([v[4] for v in active]))
    return dict(trial=trial, one_active=activity[5:-5].count(1), two_active=activity[5:-5].count(2),
                retained={ROLES[m]: summarize(updates) for m, updates in worlds.items()})


def analyze(text, header, rows, *, paired, required=False, release=None, trial=None, water=False):
    """Call only after checking the parent route, closure, CSV identity and frame count."""
    has_beads = "GENESIS_RAIN_WATER" in text
    has_slots = "GENESIS_RAIN_SLOTS" in text
    has_bound = "GENESIS_RAIN_BOUND" in text
    if ("-verifywaterbounds" in text.lower() or "-rainsky" in text.lower()
            or (paired and "GameThread/WandererHiddenHair" in header)):
        require(has_bound)
    require(not has_bound or has_slots)
    require(not has_slots or has_beads)
    if paired and ("-settlepair" in text.lower() or "EMBODY_HAIR bound" in text):
        require(has_slots)
    require(not water or has_beads)
    if (trial is None and not required and not has_beads and "GENESIS_RAIN_FRAME" not in text
            and not any(k.startswith("GenesisRain") for k in header)):
        return None
    require(len(rows) > 10 and all(header.count(f) == 1 for f in (*FIELDS, "FrameTime")))
    start, = START.finditer(text)
    stop, = STOP.finditer(text)
    origin = int(start[1])
    require(start.start() < stop.start() and int(stop[2]) == len(rows)-1
            and int(stop[1]) == (origin+len(rows)-1) % 1000)
    indices = [header.index(k) for k in (*FIELDS, "FrameTime")]
    expected = {2, 3} if paired else {0}
    data = []
    for row in rows:
        require(all(i < len(row) and row[i] for i in indices))
        prep, submit, builds, frame = [float(row[i]) for i in indices]
        require(all(math.isfinite(x) and 0 <= x < 1e8 for x in (prep, submit, frame)))
        require(frame > 0 and builds.is_integer() and 0 <= builds <= len(expected))
        require(bool(prep) == bool(submit) and (prep or not builds))
        data.append((prep, submit, int(builds), frame))

    # A single GT CSV row can have two updates. Never charge its full time
    # to the one world which logged a slow update or a mesh allocation.
    last = {}
    counts = [0]*len(rows)
    logged = {}
    initial = {}
    logged_roles = [0]*len(rows)
    events = []
    previous = -1
    for match in EVENT.finditer(text):
        tag, frame, mode, seq, quads, old, capacity = map(int, match.groups()[:7])
        prep, submit, total = map(float, match.groups()[7:])
        require(mode in expected and previous <= frame and tag == frame % 1000)
        previous = frame
        require(abs(prep+submit-total) <= .000151 and prep > 0 and submit > 0)
        require(0 <= quads <= capacity and capacity in (2048, 4096, 7648))
        if mode not in last:
            require((seq, old, capacity) == (1, 0, 2048))
        else:
            prior, sample, size = last[mode]
            require(prior < frame and sample < seq and size == old)
            require(capacity == old or (quads > old and capacity == min(7648, old*2)))
        last[mode] = frame, seq, capacity
        rebuild = old != capacity
        require(rebuild or total >= 4.)
        raw = None
        if match.start() < start.start():
            initial[mode] = capacity
        if start.start() < match.start() < stop.start():
            # UE prefixes wrap every 1000 frames. Do not choose between
            # multiple possible matches, even when one has a closer time.
            raw, = range((tag-origin) % 1000, len(rows), 1000)
            counts[raw] += int(rebuild)
            logged_roles[raw] += 1
            p, s = logged.get(raw, (0., 0.))
            logged[raw] = p+prep, s+submit
        events.append(dict(role=ROLES[mode], raw=raw, sample=seq, quads=quads, old=old,
                           capacity=capacity, prepare_ms=prep, submit_ms=submit, total_ms=total))
    require(set(last) == expected and len(events) == text.count("GENESIS_RAIN_FRAME"))
    require(counts == [v[2] for v in data])
    for i, (a, b, _, _) in enumerate(data):
        p, s = logged.get(i, (0., 0.))
        # Each unreported world must be below the slow-update threshold.
        require(a+b-p-s <= 4.*(len(expected)-logged_roles[i])+.00041)
    for i, (p, s) in logged.items():
        a, b = data[i][:2]
        require(a+.00021 >= p and b+.00021 >= s)
        if not paired:
            require(abs(a-p) <= .00011 and abs(b-s) <= .00011)

    def window(begin, end):
        require(5 <= begin < end <= len(rows)-5)
        on = [i for i in range(begin, end) if data[i][0] > 0]
        peak = max(on, key=lambda i: data[i][0]+data[i][1], default=None)
        worst = max(range(begin, end), key=lambda i: data[i][3])
        return dict(first_raw=begin, end_exclusive=end, positive=len(on), zero=end-begin-len(on),
                    rebuilds=sum(counts[begin:end]), peak_work_raw=peak,
                    prepare_ms=stats([data[i][0] for i in on]), submit_ms=stats([data[i][1] for i in on]),
                    combined_ms=stats([data[i][0]+data[i][1] for i in on]),
                    worst_raw=worst, worst_frame_ms=data[worst][3],
                    work_on_worst_ms=(data[worst][0]+data[worst][1]) or None)

    retained = window(5, len(rows)-5)
    require(retained["positive"])
    per_world = by_world(header, rows, expected, trial, data, events, initial)
    beads = None
    if has_beads:
        from . import WetRain
        require(trial is None)
        beads = WetRain.account(text, start, stop, data, expected, ROLES, events)
    return dict(aggregation="both worlds" if paired else "standalone", per_world_counts=per_world,
                retained=retained, released=window(*release) if release else None,
                logged=len(events), first_events=events[:12], water=beads)
