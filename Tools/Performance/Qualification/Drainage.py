"""Read-only B11 generation diagnostics from pre-056 CreekReview screenshot routes."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import re

from . import Capture

FLAGS = ("-unattended -nosplash -NoSound -NoLiveCoding -NoP4 -NoRestoreOpenAssets "
         '-ExecCmds="py CreekReview.py" -NoSourceControl -NoAutoRecompile '
         "-ModelContextProtocolPort=PORT -NoThrottling -MeadowAudit -FaceControls -WaymarkTest "
         "-CreekReview -BankVersion=5 ROUTE -DepositBed -FacetSaved -WadeTest -CoastAudio "
         "-GroveTest -RainAudit -CoastShots")
SLOPE = "-DrainageViews -ReachAudit -Deterministic -fps=30"
ROUTES = {(1166, "slope"): SLOPE, (109, "slope"): SLOPE+" -DrainageSeed=109",
          (1166, "ford"): "-OutletReview -ReachAudit -WashedReview"}
# No addresses, paths or coordinates. Each camera hash covers six ordered
# request lines, stripping only process-local pointer values.
VIEWS = {
    1166: "39bb22840766973373887f78d5a15dc8a513b280b506e6d79cd0c92bdebb34ae",
    109: "75f238066fc847ccce97435db1fc99b5629806c76ef3f7342797576ada8d214f",
}
# Bed layout, creek size, trace, prepared walk, island digest. The initial
# editor preview is always the default v4 world, including on the 109 route.
SHAPES = {
    "outlet": ((309, 80321, 147, 873708, 68989), ("238.48", 30012, 363),
               (5, "212.70", 166, 776791), 9296, "84252641"),
    "preview": ((263, 68465, 132, 802788, 68689), ("219.20", 21505, 301),
                (4, "219.10", 151, 606100), 8456, "6670f321"),
    1166: ((273, 71009, 134, 818010, 68729), ("218.48", 25227, 374),
           (5, "212.70", 150, 663383), 8400, "84252641"),
    109: ((191, 49777, 105, 691026, 68149), ("169.41", 15189, 166),
          (5, "171.50", 117, 435374), 6552, "5998ed96"),
}
RECIPE = {
    1166: ("103 width_cm=140..620", "f34c09da537dea87305101aa6e38d150ae5d28d8aa00906f7479c05e52a236c8",
           "880b19859b1c1b7a33b9a02f8127713a903caed59f66a700eda3ec94c620e1dd"),
    109: ("52 width_cm=130..500", "ded9ddf5cbf99ba331afcfff1fd65e081777e07802d6a178569c142fb375b85c",
          "ec0bc2059427ef7f05059ea7af781aae779bc642c42c58de965ac0438ae545b1"),
}
BAD = re.compile(r"GENESIS_\w+ (?:FAIL|DEFER|YIELD)|: (?:Error|Fatal):|Traceback \(most recent|"
                 r"Ensure condition failed|Fatal error|Assertion failed|GPU crashed|video memory has been exhausted|"
                 r"marking job queue overflow|Failed to compile Material|Default Material will be used|"
                 r"Capture started\. CSV ID:|CsvProfile (?:start|stop)", re.I)
KEY = re.compile(r"GENESIS_(?:ROCK_FLOW|DISCHARGE|BED_LAYOUT|CREEK|DRAINAGE|REACH|ISLAND|BED|CHANNEL|PHOTO)\b|"
                 r"GENESIS_RILL (?:recipe|reverse=|PASS)|GENESIS_OUTLET PASS|"
                 r"Tracing Screenshot|LogExit: Exiting\.|Log file closed,")
TWO = r"(\d{1,6}\.\d{2})"
FOUR = r"(\d{1,6}\.\d{4})"
SHOT = r'Tracing Screenshot "ScreenShot(\d+)" taken with size: 1628 x 1062'


def require(valid):
    if not valid:
        raise ValueError("Incomplete or mixed drainage diagnostic")


def build(take, key, *, audited=True, wren=False):
    layout, creek, trace, capacity, digest = SHAPES[key]
    patches, nodes, fans, indices, scratch = layout
    length, triangles, reverse = creek
    version, raw, reaches, candidates = trace
    discharge = None
    require(not wren or key == "outlet" and audited)
    if key == "outlet" and audited:
        rate = "0.22997" if wren else "0.23207"
        if wren:
            rock, _ = take(r"GENESIS_ROCK_FLOW candidates=1 rate=0\.22997")
            reverse = 367
        tick, receipt = take("GENESIS_DISCHARGE rate_m3_s="+re.escape(rate)+" sections=685 fit_ms="+FOUR)
        require(not wren or tick == rock)
        discharge = float(receipt[1])
        require(discharge > 0)
    take(f"GENESIS_BED_LAYOUT planned=1 patches={patches} nodes={nodes} fans={fans} "
         f"indices={indices} scratch_bytes={scratch}")
    _, group = take(f"GENESIS_CREEK length_m={re.escape(length)} vertices={nodes} tris={triangles} "
                    f"reverse={reverse} ms="+TWO)
    creek_ms = float(group[1])
    if not audited:
        require(key == "outlet" and creek_ms > 0)
        take(f"GENESIS_ISLAND digest={digest} vertices=66049 sample_ms={TWO} collision_ms={TWO} total_ms={TWO}")
        return
    _, group = take(f"GENESIS_DRAINAGE version={version} raw_m={re.escape(raw)} trace_ms={FOUR} "
                    f"fit_ms={FOUR} reaches={reaches} candidates={candidates}")
    trace_ms, fit = map(float, group.groups())
    _, group = take(f"GENESIS_REACH prepared=1 verify=0 mismatches=0 vertices={nodes} bytes={capacity} walk_ms="+FOUR)
    walk = float(group[1])
    _, group = take(f"GENESIS_ISLAND digest={digest} vertices=66049 sample_ms={TWO} collision_ms={TWO} total_ms={TWO}")
    sample, section, total = map(float, group.groups())
    # These are nested intervals. Allow for rounding at the source.
    require(min(creek_ms, walk, section, sample, total) > 0)
    require(trace_ms+fit+(discharge or 0)+walk <= creek_ms+.006)
    require(creek_ms <= sample+.01 and sample+section <= total+.015)
    return dict(recipe=version, vertices=nodes, candidates=candidates, reaches=reaches,
                trace_ms=trace_ms, fit_ms=fit, discharge_ms=discharge, walk_ms=walk, creek_ms=creek_ms,
                sample_ms=sample, collision_ms=section, total_ms=total, verified_projections=False)


def records(text):
    for line in text.splitlines():
        marker = KEY.search(line)
        if marker:
            tick = re.match(r"^\[[\d.:-]+\]\[ *(\d{1,3})\]", line)
            require(tick)
            yield int(tick[1]), line[marker.start():].strip()


def review(take, route, seed):
    shots, views = [], []
    if route == "slope":
        take("GENESIS_PHOTO clean=1")
        for i in range(6):
            tick, match = take(r"GENESIS_DRAINAGE view=\d+ high="+str(int(i < 3))+r" eye=.{1,200} aim=.{1,200}")
            views.append(re.sub(r"\(0x[a-fA-F0-9]{16}\)", "()", match[0]))
            if i == 0:
                start = tick
            require(tick == (start+84*i) % 1000)
            shot, frame = take(SHOT)
            require(shot == (tick+69) % 1000)
            shots.append(int(frame[1]))
        require(sha256("\n".join(views).encode()).hexdigest() == VIEWS[seed])
        end, _ = take("GENESIS_DRAINAGE PASS transition")
        require(end == (start+84*6) % 1000)
    else:
        for _ in range(12):
            shots.append(int(take(SHOT)[1][1]))
        take("GENESIS_OUTLET PASS")
        take("GENESIS_RILL PASS banks wet_save first third runoff")
    require(len(set(shots)) == len(shots))
    return len(shots)


def sequence(text):
    stream = records(text)

    def take(pattern):
        tick, item = next(stream, (-1, ""))
        match = re.fullmatch(pattern, item)
        require(match)
        return tick, match

    return stream, take


def paired(text, *, fir_only=False, wren=False):
    """Verify the promoted outlet geometry in preview, listen host and peer."""
    prefix, suffix = text.split("GENESIS_PAIR joined ")
    # Reuse build() without ever treating a screenshot as a profile. Match the
    # actual layout as well as the digest shared with the earlier, shorter bed.
    require(not any(KEY.search(line) for line in suffix.splitlines() if "GENESIS_" in line))
    require("Tracing Screenshot" not in text and "GENESIS_FLOW_AUDIT" not in text)
    stream, take = sequence(prefix)
    builds = [build(take, "outlet", audited=not fir_only, wren=wren) for _ in range(3)]
    require(next(stream, None) is None)
    # A shared lattice and river digest can accompany two different sea
    # meshes. Never label a run by the island digest alone.
    sea = re.findall(r"GENESIS_SEA vertices=(\d+) triangles=(\d+) depth_m=5\.00 build_ms="+TWO+r"$",
                     prefix, re.M)
    require(len(sea) == prefix.count("GENESIS_SEA ") == 3 and "GENESIS_SEA " not in suffix)
    sizes = {(int(v), int(t)) for v, t, _ in sea}
    require(len(sizes) == 1 and sizes <= {(81192, 161358), (83339, 165652)})
    vertices, triangles = sizes.pop()
    for pattern in (r"GENESIS_SHINGLE count=1784\b", r"GENESIS_GROVE SM_FirNanite count=7357 ",
                    r"GENESIS_STONES count=3128 vertices=74 tiles=1887 radius_cm=490\.1\b"):
        require(len(re.findall(pattern, prefix)) == 3 and not re.search(pattern, suffix))
    require("grove=[('SM_BoulderFit', 1784), ('SM_BoulderFit', 3128), ('SM_FirNanite', 7357)]" in suffix.splitlines()[0])
    if fir_only:
        require("GENESIS_BANK_PAIR" not in text)
        return
    reverse = 8 if wren else 16
    require(re.search(rf"GENESIS_BANK_PAIR PASS wet=1836 reverse={reverse} dry=2916\s*$", prefix, re.M))
    return dict(arm="outlet", capacity_bytes=[9296]*3, checked_nodes=None, builds=builds,
                sea=dict(vertices=vertices, triangles=triangles, build_ms=[float(x[2]) for x in sea]),
                walk_ms=[row["walk_ms"] for row in builds], build_ms=[row["creek_ms"] for row in builds])


def parse(text, seen):
    Capture.exclude_staging(text)
    require(not BAD.search(text))
    uid, = re.findall(r"Session CrashGUID >\s+UECC-Windows-([a-fA-F0-9]{32})\b", text)
    require(uid.upper() not in seen)
    command, = re.findall(r"^LogInit: Command Line: (.*)$", text, re.M)
    command, substitutions = re.subn(r"(?<=-ModelContextProtocolPort=)\d{1,5}\b", "PORT", command)
    require(substitutions == 1)
    (seed, route), = [key for key, flags in ROUTES.items() if command == FLAGS.replace("ROUTE", flags)]
    stream, take = sequence(text)
    preview = build(take, "preview")
    pie = build(take, seed)
    reverse, bed, channel = RECIPE[seed]
    take(re.escape(f"GENESIS_RILL recipe ({seed}, 512.0, 84.0, 5)"))
    take("GENESIS_RILL reverse="+re.escape(reverse))
    take("GENESIS_BED digest="+bed)
    take("GENESIS_CHANNEL digest="+channel)
    shots = review(take, route, seed)
    take(r"LogExit: Exiting\.")
    take("Log file closed, .+")
    require(next(stream, None) is None and "Log file closed," in text.rstrip().splitlines()[-1])
    seen.add(uid.upper())
    return dict(mode="PIE screenshot diagnostic", route=route, seed=seed, shots=shots,
                preview=preview, pie=pie, gameplay_timing=False)


def check(path, seen):
    with path.open("rb") as handle:
        data = handle.read((8 << 20)+1)
    require(len(data) <= 8 << 20)
    return parse(data.decode("utf-8-sig").replace("\r\n", "\n"), seen)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("logs", nargs="+", type=Path)
    paths = cli.parse_args().logs
    try:
        require(len(paths) <= 24)
        sessions = set()
        print(json.dumps([check(path, sessions) for path in paths], allow_nan=False, indent=2))
    except (ValueError, OSError):
        cli.error("Expected distinct, closed drainage diagnostics")
