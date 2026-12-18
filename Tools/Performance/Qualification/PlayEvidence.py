"""Reconcile the closed lease, package, game log, effective settings and frame path.

No launch or external telemetry. Keep private pose arrays and diagnostics local.
A successful replay establishes the particular checks returned, never display FPS.
"""
import argparse
import configparser
import csv
from datetime import datetime, timezone
import hashlib
import json
import math
from pathlib import Path
import re

from Tools import FrameAudit
from Tools.Performance.Arrival import Replay
from . import FrameTails, PlayPlan, PlayRoute

VIEW = ("PosX", "PosY", "PosZ", "ForwardX", "ForwardY", "ForwardZ", "UpX", "UpY", "UpZ")
BEGIN = {"boot": 8, "loop": 45, "trees": 90, "creek": 90, "coast": 35, "finder": 28, "cloak": 110}
END = {"cloak": 480}
DEAD = ("Fatal error", "Ensure condition", "GENESIS_REVIEW YIELD", "Failed to compile Material",
        "Video memory has been exhausted", "GPU Crashed", "LogWindows: Error:")


def require(condition, reason):
    if not condition:
        raise ValueError(reason)


def stamp(text, word):
    for line in text.splitlines():
        if word in line and (m := Replay.STAMP.match(line)):
            t = datetime.strptime(m[1], "%Y.%m.%d-%H.%M.%S:%f")
            return t.replace(tzinfo=timezone.utc).timestamp()


def settings(path):
    """Separate saved quality levels from console overrides and device flags."""
    ini = configparser.ConfigParser(interpolation=None)
    with path.open(encoding="utf-8-sig") as stream:
        ini.read_file(stream)
    group = ini["ScalabilityGroups"]
    for key in ("ViewDistance", "AntiAliasing", "Shadow", "GlobalIllumination", "Reflection",
                "PostProcess", "Texture", "Effects", "Foliage", "Shading", "Landscape"):
        require(group.getint("sg."+key+"Quality") == 3, "Missing Epic "+key)
    video = ini["/Script/Engine.GameUserSettings"]
    require(video.getint("ResolutionSizeX") == 2560 and video.getint("ResolutionSizeY") == 1600
            and video.getboolean("bUseVSync") is False and video.getboolean("bUseDynamicResolution") is False
            and video.getfloat("FrameRateLimit") == 0., "Private display settings")
    return dict(quality=dict(group), fullscreen=video.getint("FullscreenMode"),
                hdr=video.getboolean("bUseHDRDisplayOutput"))


def startup(text, started):
    # Intervals from the launcher's clock to log markers. Movement observed
    # by the renderer is independently checked from subsequent CSV positions.
    items = {}
    for k, label in (("map_loaded", " seconds to LoadMap("),
                     ("engine_ready", "(Engine Initialization) Total time:"),
                     ("discovery", "GENESIS_DISCOVERY gaze=active field=ready"),
                     ("move_command", 'CSVEvent "CsvExecCommand : Input.+key W"'),
                     ("exit_requested", "FPlatformMisc::RequestExit("),
                     ("exit_log", "LogExit: Exiting.")):
        t = stamp(text, label)
        items[k] = None if t is None else round(1000*(t-started), 2)
    require(all(0 <= items[k] for k in ("engine_ready", "discovery", "exit_requested", "exit_log")),
            "Missing or reversed game markers")
    items["pso_wait_threshold_max_ms"] = max((float(v) for v in Replay.WAIT.findall(text)), default=None)
    items["pso_hitch_milestone"] = max((int(x[0]) for x in Replay.HITCH.findall(text)), default=None)
    items["map_components_ms"] = {}
    for name, pattern in (
            ("creek", r"GENESIS_CREEK .+? ms=([\d.]+)"), ("sea", r"GENESIS_SEA .+? build_ms=([\d.]+)"),
            ("fir_registration", r"GENESIS_GROVE SM_FirNanite .+? register_ms=([\d.]+)"),
            ("rock_registration", r"GENESIS_GROVE SM_BoulderFit .+? register_ms=([\d.]+)"),
            ("sample", r"GENESIS_ISLAND .+? sample_ms=([\d.]+)"),
            ("collision", r"GENESIS_ISLAND .+? collision_ms=([\d.]+)"),
            ("island", r"GENESIS_ISLAND .+? total_ms=([\d.]+)")):
        m = re.search(pattern, text)
        items["map_components_ms"][name] = float(m[1]) if m else None
    return items


def route_checks(name, path, text):
    a = BEGIN.get(name, 410 if name in PlayPlan.FACES_BY_KEY else 6)
    taken = path[a:END.get(name)]
    require(taken and all(all(math.isfinite(x) for x in p) and
                          .98 < math.hypot(*p[3:6]) < 1.02 for p in taken), "Missing or invalid eye")
    arc = [math.degrees(math.atan2(p[4], p[3])) for p in path]
    def rotation(start, end):
        return sum((v-u+180) % 360 - 180 for u, v in zip(arc[start:end], arc[start+1:end+1]))
    distances = [math.dist(taken[0][:3], p[:3]) for p in taken]
    result = dict(max_eye_excursion_m=max(distances)/100, end_distance_m=distances[-1]/100,
                  timing_start=a, view_switches=re.findall(r"GENESIS_VIEW first=(\d)", text))
    issues = []
    if name in ("boot", "loop", "trees", "creek", "coast", "finder", "cloak"):
        moving = next((a+i for i in range(len(taken)-2)
                       if all(distances[i+j] > 5 for j in range(3))), None)
        result["sustained_eye_change_row"] = moving
        if moving is None or max(distances) < 200:
            issues.append("no sustained movement")
    if name == "cloak":
        toggles = [(int(frame),mode) for frame,mode in re.findall(
            r"\[\s*(\d+)\]LogTemp: Display: GENESIS_VIEW first=(\d)", text)]
        if (len(toggles) != 2 or not 45 <= toggles[0][0] <= 52 or not 531 <= toggles[1][0] <= 538
                or max(distances) < 3500 or "GENESIS_FACE selected=" in text):
            issues.append("first-person run")
    if name in ("boot", "finder", "cloak") and result["view_switches"] != ["1", "0"]:
        issues.append("perspective pair")
    if name in ("loop", "trees", "creek", "coast"):
        start = {"loop": 200, "trees": 250, "creek": 250, "coast": 567}[name]
        result["yaw_degrees"] = rotation(start-3, start+79)
        if abs(abs(result["yaw_degrees"])-360) > 3:
            issues.append("rotation")
    if name == "loop":
        result["return_turn"] = rotation(607, 680)
        if abs(abs(result["return_turn"])-180) > 3 or distances[-1] > max(distances)*.55:
            issues.append("return")
    if name == "weather":
        # Unreal's [frame] field wraps at 1000. Select and settle must
        # alternate once per scheduled face before each visual witness.
        reached = [(int(frame),kind,int(slot)) for frame,kind,slot in re.findall(
            r"\[\s*(\d+)\]LogTemp: Display: GENESIS_FACE (selected|settled)=(\d+)\b", text)]
        result["weather"] = reached
        if len(reached) != 10:
            issues.append("incomplete weather")
        else:
            for i, (at,key) in enumerate(PlayPlan.WEATHER):
                start, end = reached[2*i:2*i+2]
                if (start[1:] != ("selected",i) or end[1:] != ("settled",i) or
                    (start[0]-at)%1000 > 7 or not 216 <= (end[0]-at)%1000 < 228):
                    issues.append("weather "+key)
    if name in PlayPlan.FACES_BY_KEY:
        face = list(PlayPlan.FACES_BY_KEY).index(name)
        result["face"] = PlayPlan.FACES_BY_KEY[name]
        settled = re.search(r"\[\s*(\d+)\]LogTemp: Display: GENESIS_FACE settled="+str(face)+r"\b", text)
        if not settled or int(settled[1]) >= a or f"GENESIS_FACE selected={face} " not in text:
            issues.append("unsettled face")
    result["issues"] = issues
    return result


def check_lease(lease, record):
    require(lease["owner"] == "optimization" and lease["job"] == "Play"+record["args"]["label"]
            and lease["outcome"] == "released" and lease["contended"] is False
            and lease["code"] == lease["childCode"] == record["exit"] == 0
            and lease["started"] <= record["started"] < lease["finished"]
            and record["yielded"] is False and record["clean"] is True, "Incomplete or contended launch")


def observations(root, label, *, pictures=False, ground=False):
    require(re.fullmatch(r"\d{3,4}-Play[A-Za-z][a-zA-Z0-9]{0,18}", label), "Invalid local label")
    evidence = root / "Evidence"
    record = PlayRoute.read(evidence / (label+".json"))
    args = argparse.Namespace(**record["args"])
    require(label == f"{args.slot:03}-Play{args.label}" and
            re.fullmatch(r"window-optimization-[0-9]+\.json", record["lease"]), "Unrecognized session")
    check_lease(PlayRoute.read(evidence / record["lease"]), record)
    require(record.get("version") == PlayPlan.VERSION, "Unversioned pilot")
    for key in ("published", "verified"):
        pkg = PlayRoute.read(evidence / f"{args.slot:03}-{key}.json")
        require(pkg["sha"] == args.sha and pkg["id"] == args.slot and
                pkg["map"].endswith("/L_Windward") and pkg["target"] == "Win64 Development", "Package")
    require(args.slot != 93 or args.sha == PlayRoute.BASE, "Wrong baseline")
    require(args.pictures == pictures and bool(getattr(args, "probe", None)) == ground and
            not args.trace and args.route not in ("geometry", "front"), "Use separate diagnostic evidence")
    profile = root / "Tests" / label
    log = evidence / (label+".log")
    require(log.stat().st_size < 32 << 20, "Excessive log")
    text = log.read_text(encoding="utf-8", errors="replace")
    frames, events, params = PlayRoute.command(args, profile, log)
    require(re.findall(r"LogInit: Command Line: +(.+)", text) == [" ".join(params)] and
            frames == record["frames"] and record["events"] == [list(e) for e in events],
            "Wrong executable arguments or schedule")
    require("GENESIS_ISLAND digest=84a44bd3 vertices=66049" in text and "LogExit: Exiting." in text and
            "GENESIS_DISCOVERY gaze=active field=ready" in text and not any(k in text for k in DEAD),
            "Incomplete gameplay or runtime error")
    if not pictures:
        require(not list(profile.rglob("*.png")), "Separate pictures")
    csvs = list((profile / "Saved/Profiling/CSV").glob("*.csv"))
    require(len(csvs) == 1 and record["csv"] == [str(csvs[0].relative_to(profile))], "CSV identity")
    source = csvs[0]
    ids = re.findall(r"Capture started\. CSV ID: ([0-9a-fA-F]{32})", text)
    require(len(ids) == 1, "Capture id")
    begin = BEGIN.get(args.route, 410)
    if pictures or ground:
        require(0 < source.stat().st_size < 64 << 20, "Diagnostic capture bounds")
        with source.open("rb") as ending:
            ending.seek(max(0, source.stat().st_size - 65536))
            trailer = ending.read().decode("utf-8", errors="replace").splitlines()[-1]
        require(re.findall(r"\[csvid\],([a-fA-F0-9]{32}),", trailer) == ids and
                "[csvmaxfilebytesreached],0," in trailer, "Diagnostic identity or size")
        tail = None
    else:
        tail = FrameTails.summarize(source, expected_id=ids[0], begin=begin, end=END.get(args.route))
        require(tail["raw_frames"] == frames and tail["boot_capture"] == args.preinit, "Wrong clock or length")
    with FrameTails._CSV_LOCK, source.open(encoding="utf-8-sig", newline="") as stream:
        previous = csv.field_size_limit(1 << 20)
        try:
            header, rows, context = FrameAudit.capture(stream)
        finally:
            csv.field_size_limit(previous)
    require(len(rows) == frames, "Missing capture rows")
    require(context["systemresolution.resx"] == "2560" and context["systemresolution.resy"] == "1600"
            and context["config"] == "Development" and context["rhiname"] == "D3D12" and
            context["engineversion"].startswith(pkg["engine"]), "Build, RHI or output mismatch")
    require(all(header.count("View/"+k) == 1 for k in VIEW), "Ambiguous view")
    lookup = [header.index("View/"+k) for k in VIEW]
    eye = [tuple(float(row[i]) for i in lookup) for row in rows]
    for frame, cmd in events:
        require(f"CsvExecCommand : {cmd}##" in rows[frame-1][0], "Missing or mistimed "+cmd)
    values = {k.lower():v for k,v in re.findall(r'\]\s*([\w.]+) = "([^"]+)"\s+LastSetBy:', text)}
    for k, v in (("t.maxfps", 0), ("r.vsync", 0), ("r.dynamicres.operationmode", 0),
                 ("r.screenpercentage", 100), ("r.secondaryscreenpercentage.gameviewport", 100),
                 ("r.gpucsvstatsenabled", 1), ("sg.shadowquality", 3)):
        require(float(values.get(k, "nan")) == v, f"Unverified {k}")
    trial = {"async-shadow": ("r.shadow.virtual.asyncprojection", 1),
             "async-tsr": ("r.tsr.asynccompute", 3), "pool4": ("r.pso.precompilethreadpoolsizemax", 4)}
    if getattr(args, "detail", False):
        for key in PlayRoute.DETAIL:
            require(key.lower() in values, "Missing "+key)
        for key in ("r.shadow.virtual.cache", "r.shadow.virtual.usehzb"):
            require(float(values[key]) == 1, "Inactive shadow cache or HZB")
        require(float(values["r.shadow.virtual.dynamichzb"]) == int(args.policy=="dynamic-hzb"),
                "Unexpected dynamic shadow hierarchy")
    if args.policy in trial:
        key, expect = trial[args.policy]
        require(float(values.get(key, "nan")) == expect, "Inactive candidate")
    context["settings"] = settings(profile/"Saved/Config/Windows/GameUserSettings.ini")
    route = route_checks(args.route, eye, text)
    digest = hashlib.sha256(json.dumps(eye[begin:END.get(args.route)], allow_nan=False).encode()).hexdigest()
    scene = {}
    for key, query in (
            ("creek", r"GENESIS_CREEK (length_m=.+? reverse=\d+) ms="),
            ("sea", r"GENESIS_SEA (vertices=.+? depth_m=.+?) build_ms="),
            ("firs", r"GENESIS_GROVE SM_FirNanite count=(\d+) "),
            ("rocks", r"GENESIS_GROVE SM_BoulderFit count=(\d+) "),
            ("shingle", r"GENESIS_SHINGLE count=(\d+)"),
            ("cloud", r"GENESIS_CLOUD linked key=(.+)")):
        matches = re.findall(query, text)
        require(len(matches) == 1, "Missing or repeated "+key)
        scene[key] = matches[0]
    scene["climate"] = re.findall(r"GENESIS_FACE ((?:selected|settled)=.+)", text)
    context["scene"] = scene
    context["audio"] = "muted output" if getattr(args, "mix", False) else "disabled"
    if getattr(args, "mix", False):
        require(re.search(r"LogAudio: .*Audio Device \(ID: \d+\) registered with world 'L_Windward'", text)
                and "Audio Device Manager Initialized" in text, "No active Windward audio device")
        if args.route == "creek" and args.slot >= 94:
            require(re.search(r"GENESIS_CREEK_AUDIO [^\n]+voices=1/",text), "No creek voice")
    return dict(source_sha=args.sha, route=args.route, policy=args.policy, ac=record["ac"],
                launch_s=record["elapsed"], trace_sha=hashlib.sha256(source.read_bytes()).hexdigest(),
                capture_id=ids[0], profile=context, pose_sha=digest, checks=route,
                stages=startup(text, record["started"]), timing=tail, eye=eye,
                controls={k:values.get(k.lower()) for k in PlayRoute.queries(args)})


def timings(root, label):
    return observations(root, label)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("label")
    a = parser.parse_args()
    report = timings(a.root, a.label)
    report.pop("eye")
    print(json.dumps(report, allow_nan=False))
    raise SystemExit(2 if report["checks"]["issues"] else 0)
