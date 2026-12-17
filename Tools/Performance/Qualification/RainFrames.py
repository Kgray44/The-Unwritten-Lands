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


def analyze(text, header, rows, *, paired, required=False, release=None):
    """Call only after checking the parent route, closure, CSV identity and frame count."""
    if not required and "GENESIS_RAIN_FRAME" not in text and not set(FIELDS).intersection(header):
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
        if start.start() < match.start() < stop.start():
            # UE prefixes wrap every 1000 frames. Do not choose between
            # multiple possible matches, even when one has a closer time.
            raw, = range((tag-origin) % 1000, len(rows), 1000)
            counts[raw] += int(rebuild)
            p, s = logged.get(raw, (0., 0.))
            logged[raw] = p+prep, s+submit
        events.append(dict(role=ROLES[mode], raw=raw, sample=seq, quads=quads, old=old,
                           capacity=capacity, prepare_ms=prep, submit_ms=submit, total_ms=total))
    require(set(last) == expected and len(events) == text.count("GENESIS_RAIN_FRAME"))
    require(counts == [v[2] for v in data])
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
    return dict(aggregation="both worlds" if paired else "standalone", per_world_counts=None,
                retained=retained, released=window(*release) if release else None,
                logged=len(events), first_events=events[:12])
