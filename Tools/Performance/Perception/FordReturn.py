"""Read one closed v5 fixed-clock Tide or Rain diagnostic, never a live capture.

python -B -m Tools.Performance.Perception.FordReturn <closed-log>
Times relative to the scripted ford lens return are simulation seconds.
ROOTS covers populated keys only. GRASS_FIT is a selective placement clock
including diagnostic work, before registration. Equal printed fields do not
establish transform identity, cacheability, visibility or performance gains.
"""
import argparse
from collections import Counter
import json
from pathlib import Path
import re

from . import Sleeve

LIMIT = 5 << 20
WORLD = "/Game/UnwrittenLands/Worlds/Maps/UEDPIE_0_L_Windward"
COMMAND = ('-unattended -nosplash -NoSound -NoLiveCoding -NoP4 -NoRestoreOpenAssets '
           '-ExecCmds="py CreekReview.py" -NoSourceControl -NoAutoRecompile -ModelContextProtocolPort=PORT '
           '-NoThrottling -MeadowAudit -FaceControls -WaymarkTest -CreekReview -StoneAudit -CreekFlowAudit '
           '-LegAudit -RootAudit -RockSprayAudit -StepReview -FootSurvey -SteeringAudit -StreamFoamAudit '
           '-CheckFleckWater -FleckShower -Deterministic -benchmark -fps=60 -WakeReview -ReachAudit '
           '-WashedReview -DepositBed -OutletSaved -WadeTest -CoastAudio -GroveTest -RainAudit -CoastShots')
EXTRA = " -FleckSteps -FleckFaceCache -FleckThreadTrial"
WEATHER = {840: "1.0", 930: "0.12", 990: "0.88", 1260: "mouth",
           1380: "0.0", 1455: "1.0", 1590: "0.0", 1680: "ford"}
FORD = 28 * 60
VIEWS = dict(zip((222, 246, 270, 408, 423, 438, 494, 720, 735, 750, 3726, 3741, 3756, 3812),
                 "rock rock rock idle idle idle turn side side side idle idle idle turn".split(), strict=True))
TILE = r"tile=(-?\d{1,3})/(-?\d{1,3}) kept=(\d{1,4}) "
ROOT = re.compile("ROOTS " + TILE + r"seated=(\d+) narrowed=(\d+) initial_cm=\d+\.\d{3} residual_cm=\d+\.\d{5}")
FIT = re.compile("GRASS_FIT " + TILE + r"trimmed=(\d+) removed=(\d+) fringe=(\d+) placement_us=(\d{1,8}\.\d\d)")
BATCH = re.compile(r"FOAM_BATCH t=(\d{1,2}\.\d{5}) wet=([01]\.\d{6}) probes=(\d{1,3})")
ACTION = re.compile(r"FLECK_WEATHER t=(\d+\.\d{5}) target=(\S+) wet=([01]\.\d{6})")
MEADOW = re.compile(r"MEADOW eye=(-?\d+)/(-?\d+) tiles=(\d+) batches=(\d+) patches=(\d+) lod_scale=0.70")
EXTRA_ADD = re.compile(r"CUT_ADD us=(\d{1,9}\.\d{3}) over=([01]) populated=([01])")
WATCH = re.compile(r"GENESIS_(?:ROOTS|GRASS_FIT|MEADOW|CUT_ADD|FOAM_BATCH|FOAM_VIEW|FLECK_WEATHER|RILL recipe|ISLAND)\b")


def require(ok, why):
    if not ok:
        raise ValueError(why)


def session(text, study=False):
    Sleeve.check(text)
    command, = re.findall(r"LogInit: Command Line: (.*)", text)
    command, ports = re.subn(r"(?<=-ModelContextProtocolPort=)\d+", "PORT", command)
    expected = COMMAND.replace("-FleckShower ", "-FleckShower -MeadowCutStudy ") if study else COMMAND
    trial = command == expected.replace(" -Deterministic", EXTRA + " -Deterministic")
    require(ports == 1 and (trial or command == expected) and trial == ("GENESIS_FOAM_STEP " in text)
            and "Fleck water mismatch" not in text and "GENESIS_PAIR " not in text, "route mismatch")
    markers = ("LogPlayLevel: Creating play world package:", "LogWorld: Bringing World ",
               "PIE: Play in editor total start time ", "GENESIS_RILL recipe ",
               "GENESIS_CONTACT_SURVEY PASS", "LogWorld: BeginTearingDown for ",
               "LogExit: Exiting.", "Log file closed,")
    lines = text.splitlines()
    indices = []
    for marker in markers:
        index, = (i for i, line in enumerate(lines) if marker in line)
        indices.append(index)
    create, world, start, recipe, passed, end, _, close = indices
    require(indices == sorted(indices) and close == len(lines)-1 and
            all(re.search(re.escape(WORLD)+r"\b", lines[i]) for i in (create, world, end)) and
            lines[recipe].endswith("GENESIS_RILL recipe (1166, 512.0, 84.0, 5)"), "mixed world")
    preview, play = (i for i, line in enumerate(lines) if "GENESIS_ISLAND " in line)
    require(preview < create < world < play < start and all(
        "GENESIS_ISLAND digest=84252641 vertices=66049 " in lines[i] for i in (preview, play)), "island")
    require(not any(WATCH.search(row) for row in lines[preview+1:play]+lines[play+1:start]+lines[end:]),
            "unexpected work outside PIE")
    return lines[start:end], passed-start, trial


def parse(text, *, study=False):
    """returns is ordered by generation. frame and time_s are relative to the ford marker."""
    require(len(text) <= LIMIT, "oversized")
    text = text.replace("\r\n", "\n")
    lines, passed, trial = session(text, study)
    extras = [{}, {}, {}]
    over = set()
    settled_at = {}
    root_frames = Counter()
    phases = [{}, {}, {}]
    fits = [{}, {}, {}]
    frames = Counter()
    settled = []
    actions = []
    views = []
    phase = 0
    tick = 120
    prior = stamp = wet = None
    for i, line in enumerate(lines):
        if not WATCH.search(line):
            continue
        row = Sleeve.ROW.fullmatch(line)
        require(row, "missing prefix")
        frame, tag, event = int(row[1]), row[2], row[3]
        python = event.startswith(("FLECK_WEATHER ", "RILL recipe ", "FOAM_VIEW "))
        require(tag == ("LogPython" if python else "LogTemp: Display"), "unexpected producer")
        if event.startswith("RILL recipe "):
            require(tick == 120, "late recipe")
            continue
        if batch := BATCH.fullmatch(event):
            tick += 1
            stamp, wet, probes = batch.groups()
            # A prefix jump at 2.15 s is editor startup. The simulation lattice
            # still includes all 3811 batches, including one after survey PASS.
            require(abs(float(stamp)*60-tick) < .001 and 0 <= float(wet) <= 1
                    and 1 <= int(probes) <= 104 and (i > passed) == (tick == 3931), "batch")
            if tick > 121:
                require((frame-prior) % 1000 in ((1, 2, 3) if tick == 129 else (1,)), "frame gap")
            prior = frame
            continue
        require(i < passed, "late sample")
        if event.startswith("FOAM_VIEW "):
            require(tick in VIEWS and frame == prior and event.startswith(f"FOAM_VIEW {VIEWS[tick]} t={stamp} ")
                    and event.endswith((" control=0", " control=0 hidden=0")), "wrong lens")
            views.append(tick)
            continue
        if action := ACTION.fullmatch(event):
            require(frame == prior and action.groups() == (stamp, WEATHER.get(tick), wet), "weather")
            actions.append(tick)
            if action[2] in ("mouth", "ford"):
                phase += 1
                require(phase <= 2, "duplicate transition")
            continue
        # Between the last batch and the next one, a ROOTS line must carry
        # the next batch's prefix. Match that batch on the next loop iteration.
        if phase:
            require(frame == (prior+1) % 1000 and tick < 3930, "unbracketed work")
        if add := EXTRA_ADD.fullmatch(event):
            elapsed, late = float(add[1]), int(add[2])
            at = tick+1-(FORD if phase == 2 else 1260)
            require(study and phase and phase not in over and at >= 5 and at % 6 in (5, 0)
                    and (not settled or settled[-1][0] != phase)
                    and all(at-t >= 5 for t in extras[phase]), "unexpected extra addition")
            # A logged value of exactly 1500.000 may round from either side.
            require(0 < elapsed and (elapsed == 1500 or late == int(elapsed > 1500)), "extra cost")
            require((phase != 2 or add[3] == "1") and root_frames[phase, at] == int(add[3]),
                    "missing or mixed populated extra addition")
            extras[phase][at] = (elapsed, int(add[3]))
            if late:
                over.add(phase)
            continue
        if meadow := MEADOW.fullmatch(event):
            if phase:
                eye_x, eye_y, tiles, count, plants = map(int, meadow.groups())
                expected = (11695, -1715) if phase == 1 else (-562, -1828)
                require((eye_x, eye_y) == expected and count == len(phases[phase])
                        and plants == sum(r["count"] for r in phases[phase].values())
                        and (tiles == count if phase == 2 else tiles > count), "settlement")
                settled.append((phase, count))
                settled_at[phase] = tick+1-(FORD if phase == 2 else 1260)
            continue
        root = ROOT.fullmatch(event)
        entry = root or FIT.fullmatch(event)
        require(entry and (not settled or settled[-1][0] != phase), "malformed or late tile")
        x, y, count, a, b = map(int, entry.groups()[:5])
        key = x, y
        group = phases[phase]
        require(1 <= count <= 1440, "population")
        if root:
            require(key not in group and b <= a <= count, "duplicate or inconsistent roots")
            if phase:
                at = tick+1-(FORD if phase == 2 else 1260)
                require(at not in extras[phase], "root after an extra addition")
                root_frames[phase, at] += 1
            frames[phase, frame] += 1
            require(frames[phase, frame] <= 4, "generation burst")
            group[key] = dict(key=key, count=count, frame=tick+1-FORD, detail=event, index=i, prefix=frame)
        else:
            require(key in group and group[key]["index"] == i-1 and group[key]["prefix"] == frame
                    and group[key]["count"] == count and a+int(entry[6]) <= count
                    and a+b+int(entry[6]) > 0 and float(entry[7]) > 0, "unmatched placement")
            fits[phase][key] = (event.split(" placement_us=")[0], float(entry[7]))

    initial, mouth, final = phases
    require(tick == 3931 and actions == list(WEATHER) and views == list(VIEWS)
            and settled == [(1, len(mouth)), (2, len(final))]
            and initial and mouth and final and not (mouth.keys() & initial.keys()), "incomplete route")
    for zone in (1, 2):
        for key, item in phases[zone].items():
            at = item["frame"] + (420 if zone == 1 else 0)
            if at in extras[zone] and key in fits[zone]:
                require(extras[zone][at][0]+.00551 >= fits[zone][key][1], "extra shorter than placement")
        for at in extras[zone]:
            require(at < settled_at[zone] and (zone == 1 or
                    root_frames[zone, at-(3 if at % 6 == 5 else 4)] > 0), "extra without normal work")
    returns = []
    for key, record in final.items():
        fit, cost = fits[2].get(key, (None, None))
        require(key in initial and initial[key]["detail"] == record["detail"]
                and fits[0].get(key, (None,))[0] == fit, "return mismatch")
        frame = record["frame"]
        returns.append(dict(key=key, count=record["count"], frame=frame, time_s=frame/60, placement_us=cost))
    ticks = sorted({r["frame"] for r in returns})
    require(ticks[0] == 2 and {t for t in ticks if (t-2) % 6} == set(extras[2])
            and bool(extras[2]) == study, "unexpected meadow tick")
    timed = [r for r in returns if r["placement_us"] is not None]
    # Sum the printed hundredths within a tick. No estimate for missing
    # fits, bare keys or registration. 1500 us is the post-addition check.
    printed = Counter()
    for row in timed:
        printed[row["frame"]] += round(row["placement_us"]*100)
    return dict(fleck_trial=trial, cut_study=study, extra_adds=len(extras[2]), overrun=2 in over,
                extra_us=sum(t for t, _ in extras[2].values()), mouth_extra_adds=len(extras[1]),
                mouth_extra_populated=sum(n for _, n in extras[1].values()),
                mouth_extra_us=sum(t for t, _ in extras[1].values()), mouth_overrun=1 in over,
                settled_frame=settled_at[2], mouth_settled_frame=settled_at[1],
                phase_keys=list(map(len, phases)), plants=sum(r["count"] for r in returns),
                largest=max(r["count"] for r in returns), first_frame=ticks[0], last_frame=ticks[-1],
                first_s=round(ticks[0]/60, 6), last_s=round(ticks[-1]/60, 6),
                generation_ticks=len(ticks), peak_keys=max(Counter(r["frame"] for r in returns).values()),
                sampled=len(timed), unsampled=len(returns)-len(timed), sampled_plants=sum(r["count"] for r in timed),
                unsampled_plants=sum(r["count"] for r in returns if r["placement_us"] is None),
                ticks_without_fit=len(ticks)-len(printed), sampled_us=sum(printed.values())/100,
                peak_sampled_tick_us=max(printed.values(), default=0)/100 if timed else None,
                sampled_ticks_over_1500us=sum(value > 150000 for value in printed.values()), returns=returns)


def read(path, *, study=False):
    with Path(path).open("rb") as f:
        data = f.read(LIMIT+1)
    require(len(data) <= LIMIT, "oversized")
    return parse(data.decode("utf-8-sig"), study=study)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log")
    cli.add_argument("--study", action="store_true", help="Require actual opt-in extra work")
    args = cli.parse_args()
    try:
        result = read(args.log, study=args.study)
    except (OSError, ValueError):
        cli.error("Need a complete matching fixed-clock ford diagnostic")
    result.pop("returns")
    print(json.dumps(result, sort_keys=True))
