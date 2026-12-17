"""Reconcile 066 contacts, 069 capacity and 070 conservative rejection evidence."""
import re

from Tools import FrameAudit


TAG = r"^\[[\d.:-]+\]\[\s*(\d{1,3})\]LogTemp: Display: GENESIS_RAIN_"
COST = re.compile(TAG+r"COST view=L_Windward frames=(\d{1,8}) peak_quads=(\d{1,4}) capacity=(\d{1,4}) "
                  r"mean_ms=\d+\.\d{4} peak_ms=\d+\.\d{4} submit_mean_ms=\d+\.\d{4} submit_peak_ms=\d+\.\d{4} "
                  r"ground=(\d{1,9}) character=(\d{1,9})$")
WATER = re.compile(TAG+r"WATER mode=([023]) frames=(\d{1,8}) probes=(\d{1,9}) creek=(\d{1,9}) "
                   r"ocean=(\d{1,9}) peak_beads=(\d{1,3})$")
TOTALS = ("frames", "probes", "creek", "ocean", "ground", "character")


def require(ok):
    if not ok:
        raise ValueError("Missing or inconsistent water bead records")


SLOTS = re.compile(TAG+r"SLOTS mode=([023]) frames=(\d{1,8}) tickets=(\d{1,9}) blocked=(\d{1,9}) recoverable=(\d{1,9})$")
SLOT_TOTALS = ("tickets", "blocked", "recoverable_pairs")
BOUND = re.compile(TAG+r"BOUND mode=([023]) frames=(\d{1,8}) rejected=(\d{1,9}) saved=(\d{1,9})$")
BOUND_TOTALS = ("rejected", "saved")


def verification(text):
    command, = re.findall(r"LogInit: Command Line: ([^\r\n]+)", text)
    tokens = [s for s in command.split() if "-verifywaterbounds" in s.lower()]
    require(tokens in ([], ["-VerifyWaterBounds"]))
    require(not re.search(r"Visible rain contact rejected|Ensure condition failed", text, re.I))
    return bool(tokens)


def slot_records(text, expected, *, require_bound=False):
    """Bind consecutive cost, water and issued-ticket receipts per world.

    'recoverable' counts spare pairs after a hypothetical expiry pass.
    Misses can use no space. This is not a bound on additional probes.
    """
    bounded = "GENESIS_RAIN_BOUND" in text
    require(bounded or not (require_bound or "-verifywaterbounds" in text.lower()))
    verify = verification(text) if bounded else False
    history = {}
    prior = {}
    pending = []
    for line in text.splitlines():
        if not pending:
            if "GENESIS_RAIN_COST" not in line:
                require(not re.search(r"GENESIS_RAIN_(?:WATER|SLOTS|BOUND)", line, re.I))
                continue
            m = COST.fullmatch(line)
            require(m)
            pending.append(tuple(map(int, m.groups())))
        elif len(pending) == 1:
            m = WATER.fullmatch(line)
            require(m)
            pending.append(tuple(map(int, m.groups())))
        else:
            if len(pending) == 2:
                m = SLOTS.fullmatch(line)
                require(m)
                pending.append(tuple(map(int, m.groups())))
                if bounded:
                    continue
            (cost_tag, samples, quads, capacity, ground, body), water, slots = pending
            tag, mode, n, tickets, blocked, pairs = slots
            wet_tag, role, frames, probes, creek, ocean, peak = water
            require(mode == role and mode in expected and tag == wet_tag == cost_tag and frames == n == samples)
            require(quads <= capacity)
            record = dict(frames=n, probes=probes, creek=creek, ocean=ocean, peak_beads=peak,
                          ground=ground, character=body, tickets=tickets, blocked=blocked, recoverable_pairs=pairs)
            if bounded:
                m = BOUND.fullmatch(line)
                require(m)
                tick, owner, sample, rejected, saved = map(int, m.groups())
                require((tick, owner, sample) == (tag, mode, n))
                require(saved == (0 if verify else rejected))
                record.update(rejected=rejected, saved=saved)
            prev = prior.get(mode, dict.fromkeys(record, 0))
            change = {k: v-prev[k] for k, v in record.items()}
            require(min(change.values()) >= 0)
            require((mode in prior or n == 1) and 0 < change["frames"] <= 120)
            require(change["recoverable_pairs"] <= change["blocked"] <= change["tickets"] <= 4*change["frames"])
            hits = change["creek"]+change["ocean"]
            attempts = change["tickets"]-change["blocked"]
            require(attempts == change["probes"]+change.get("saved", 0))
            # Verification re-probes even rejected candidates. Neither arm
            # may attribute any visible hit to one of those attempts.
            require(hits+change.get("rejected", 0) <= attempts)
            require(peak <= min(32, prev["peak_beads"]+2*hits))
            require((peak >= 2) == bool(creek+ocean))
            prior[mode] = history[mode, n] = record
            require(len(history) <= 128*len(expected))
            pending.clear()
    require(not pending and set(prior) == expected)
    return history


def tidal_review(text):
    """Contact accounting only. A screenshot run cannot qualify timing."""
    require(len(text) <= 32 << 20 and not re.search(
        r"GENESIS_REVIEW YIELD|GENESIS_\w+ FAIL|: Error:|Ensure condition failed|Fatal error|"
        r"marking job queue overflow|out of video memory|Capture started\. CSV ID:", text, re.I))
    commands = re.findall(r"LogInit: Command Line: ([^\r\n]+)", text)
    require(len(commands) == 1)
    tokens = commands[0].split()
    require(all(tokens.count(flag) == 1 for flag in (
        "-unattended", "-CreekReview", "-RainAudit", "-OutletFaces", "-OutletSaved", "-Deterministic",
        "-CoastShots", "-benchmark", "-fps=60", "-OutletSprayReview", "-OutletSprayAudit")))
    require(not any(t.lower().startswith(("-hide", "-outletcost", "-surfacedemand", "-stepburst",
                                          "-waterbeadaudit", "-explorerlegacyhair")) for t in tokens))
    require(re.findall(r"GENESIS_TIDAL_VIEW face=(\d+)", text) == list("01234"))
    require(text.count("GENESIS_TIDAL_FACES PASS") == text.count("Log file closed,") == 1)
    require(text.rfind("GENESIS_TIDAL_VIEW") < text.index("GENESIS_TIDAL_FACES PASS") < text.index("Log file closed,"))
    require(max(text.rfind("GENESIS_RAIN_SLOTS"), text.rfind("GENESIS_RAIN_BOUND")) < text.index("Log file closed,"))
    reports = slot_records(text, {0})
    return dict(visual_review=True, timing=None, reports=len(reports), last=reports[max(reports)])


def account(text, start, stop, data, expected, roles, events):
    """The two worlds can have the same map name. Only a paired receipt gives a role."""
    history = {mode: [] for mode in expected}
    slots = slot_records(text, expected) if "GENESIS_RAIN_SLOTS" in text else {}
    totals = TOTALS+SLOT_TOTALS if slots else TOTALS
    if slots and "GENESIS_RAIN_BOUND" in text:
        totals += BOUND_TOTALS
    pending = None
    origin = int(start[1])
    inside = False
    allocations = {(e["role"], e["sample"]): e for e in events if e["capacity"] != e["old"]}
    for line in text.splitlines():
        if line == start[0]:
            inside = True
        if line == stop[0]:
            inside = False
        if pending:
            m = WATER.fullmatch(line)
            require(m)
            tag, mode, frames, probes, creek, ocean, peak = map(int, m.groups())
            tick, samples, quads, capacity, ground, character = map(int, pending.groups())
            require(mode in expected and frames == samples and tag == tick)
            prev = history[mode][-1] if history[mode] else dict.fromkeys(
                (*TOTALS, "peak_beads", "peak_quads", "capacity"), 0)
            raw = None
            if inside:
                raw, = range((tag-origin) % 1000, len(data), 1000)
                require(data[raw][0] > 0)
            current = dict(raw=raw, frames=frames, probes=probes, creek=creek, ocean=ocean, ground=ground,
                           character=character, peak_beads=peak, peak_quads=quads, capacity=capacity)
            require(all(current[k] >= prev[k] for k in (*TOTALS, "peak_beads", "peak_quads")))
            n = frames-prev["frames"]
            hits = creek-prev["creek"]+ocean-prev["ocean"]
            require(0 < n <= 120 and hits <= probes-prev["probes"] <= 4*n)
            require(peak <= min(32, prev["peak_beads"]+2*hits) and (peak >= 2) == bool(creek+ocean))
            require(quads <= capacity and frames <= (prev["frames"]//120+1)*120)
            if history[mode]:
                if raw is not None and prev["raw"] is not None:
                    require(raw-prev["raw"] >= n)
            else:
                require(frames == 1)
            rebuild = allocations.pop((roles[mode], frames), None)
            if rebuild:
                require(rebuild["capacity"] == capacity and rebuild["raw"] == raw and
                        rebuild["old"] == prev["capacity"] and rebuild["quads"] <= quads)
            else:
                require(capacity == prev["capacity"] and frames % 120 == 0)
            history[mode].append(current)
            if slots:
                record = slots[mode, frames]
                current.update({k: record[k] for k in totals if k not in TOTALS})
            require(len(history[mode]) <= 128)
            pending = None
        elif "GENESIS_RAIN_COST" in line:
            pending = COST.fullmatch(line)
            require(pending)
        elif "GENESIS_RAIN_WATER" in line:
            raise ValueError("Unpaired surface contact record")
    require(not pending and not allocations and not inside)
    results = {}
    for mode, records in history.items():
        retained = [r for r in records if r["raw"] is not None and 5 <= r["raw"] < len(data)-5]
        require(len(retained) >= 2)
        first, last = retained[0], retained[-1]
        results[roles[mode]] = dict(reports=len(records), first=first, last=last,
                                    checkpoints=[r for r in records if r["raw"] is not None],
                                    interval={k: last[k]-first[k] for k in totals})
        # Never divide a shared PIE frame's CPU time between the worlds.
        if mode == 0:
            windows = []
            for left, right in zip(retained, retained[1:]):
                start_raw, last_raw = left["raw"]+1, right["raw"]
                span = data[start_raw:last_raw+1]
                counts = {k: right[k]-left[k] for k in totals}
                require(sum(v[0] > 0 for v in span) == counts["frames"])
                windows.append(dict(first_raw=start_raw, last_raw=last_raw, counts=counts,
                                    cumulative_peak=right["peak_beads"],
                                    frame_ms=FrameAudit.summary([v[3] for v in span]),
                                    rain_prepare_ms=FrameAudit.summary([v[0] for v in span if v[0]]),
                                    rain_submit_ms=FrameAudit.summary([v[1] for v in span if v[1]])))
            results[roles[mode]]["windows"] = windows
    return results
