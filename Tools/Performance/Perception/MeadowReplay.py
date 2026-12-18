"""Deterministic key-only shadow experiment. Run with python -B -m ...MeadowReplay."""
from hashlib import sha256
import json
from math import pi
from pathlib import Path

from .MeadowForecast import HORIZON, MAX_FRAMES, RESERVE, Pose, Shadow, Stock, keys


# Only settled observations from closed 070 logs. Frame, rounded eye X/Y
# and count. Host splits are inferred from the two lanes and their times.
HOST = ((19, 64, 250, 46), (51, 742, 250, 52), (85, 1343, 250, 58))
SKY = ((70, -325, 0, 48), (395, -28, 0, 50), (527, -325, 0, 50),
       (623, -225, 0, 50), (677, 162, 0, 54), (731, 523, 0, 56),
       (881, 626, 0, 58), (977, 523, 0, 58))
COSTS = (50, 300, 120)


# Only the tile scheduling function is byte-identical. Version 073 adds
# root fitting after acceptance. A matching count says nothing about heights.
SOURCE_SETS = {
    "flow7": ("ffbd41e43a3fd61ff2faaaa3444a1708b52ee493195656a1e826111d4c0e95bb",
              "667095d6ab7adc0fc8139d53f00763a8ac9c399cd12c0613f1f8b1af5694d751",
              "c76ddfd51fd316f94e53cf0cbefdfbb957ac10958f32bb84b7b77b10beae5a34"),
    "windward7": ("ffbd41e43a3fd61ff2faaaa3444a1708b52ee493195656a1e826111d4c0e95bb",
                  "457854346ba87cf16126be44dab6763402fa5499bd03df621a5e30e3179ebc3d",
                  "c76ddfd51fd316f94e53cf0cbefdfbb957ac10958f32bb84b7b77b10beae5a34"),
    "recipe7": ("ffbd41e43a3fd61ff2faaaa3444a1708b52ee493195656a1e826111d4c0e95bb",
                "9505a91dd24e2198f26c7d4d9d7fd59b47d08d74a1721cf472d87bfce1ac4e3e",
                "c76ddfd51fd316f94e53cf0cbefdfbb957ac10958f32bb84b7b77b10beae5a34"),
    "080": ("ffbd41e43a3fd61ff2faaaa3444a1708b52ee493195656a1e826111d4c0e95bb",
            "bc54e3547c134592af928476c36cb144e4f4ac0ea9297daed720a0cc9db30484",
            "c76ddfd51fd316f94e53cf0cbefdfbb957ac10958f32bb84b7b77b10beae5a34"),
    "072": ("3a316dc02edd0db4fa94a238712a5cf01ff4b0af9f1b1e016c2da895945122ed",
            "b2c0d7b27b6523b6f8a0edf266c2f2dce574f344a9fe564959bbf2c5ac74894d", None),
    "073": ("ffbd41e43a3fd61ff2faaaa3444a1708b52ee493195656a1e826111d4c0e95bb",
            "0352074c7de6412d8ebad7c98f7168937799dd7cd4832aac75f69e557fd8815d",
            "c76ddfd51fd316f94e53cf0cbefdfbb957ac10958f32bb84b7b77b10beae5a34"),
    "074": ("ffbd41e43a3fd61ff2faaaa3444a1708b52ee493195656a1e826111d4c0e95bb",
            "6c2ff20acf80370ce37752ee451e90f2da29d2935469234abbb59cd7ad077056",
            "c76ddfd51fd316f94e53cf0cbefdfbb957ac10958f32bb84b7b77b10beae5a34"),
    "076": ("ffbd41e43a3fd61ff2faaaa3444a1708b52ee493195656a1e826111d4c0e95bb",
            "1319dc6c6e6d46118bc27991660dd9142a7fec8611af39491a2ae21e5f86849a",
            "c76ddfd51fd316f94e53cf0cbefdfbb957ac10958f32bb84b7b77b10beae5a34"),
    "077": ("ffbd41e43a3fd61ff2faaaa3444a1708b52ee493195656a1e826111d4c0e95bb",
            "0fadb61a1357314b29ea68c42b87ada6d51368ee1e3fa5554d5dd67886d995c9",
            "c76ddfd51fd316f94e53cf0cbefdfbb957ac10958f32bb84b7b77b10beae5a34"),
}


def source_set(meadow, island, roots):
    for version, (m, h, r) in SOURCE_SETS.items():
        if (meadow, island) == (m, h) and (r is None or roots == r):
            return version
    raise ValueError("Review changed or mixed meadow inputs")


# The 086 route logs a fitted obstacle and clips foam at its waterline.
# The three files changed together. Do not imply that old tracer paths
# qualify the new build even when all meadow scheduling inputs agree.
WATER_INPUTS = ("Creek.cpp", "CoastObstacle.h", "StreamFoam.cpp")
WATERLINE_089 = ("96967b06f208b49ddd6a99990b20672e7e9febdf", "5b81c7394903d2c39b00db3c8aa4c7cd8a7f350f",
                 "d1f7d51d927d67aca7da441b63292be4eeee2ae1")
WATER_REVISIONS = (
    ("d8bb9eaba91d7a61ed1c1eb06e1e03eb947d48af", "03af61373ebedfc75ac2a0885008f6ee4212e576",
     "7445acefc9262342d99022e5d51a8f6b7d809191"),
    ("fb97762ad58ddc432f5c7abbc68316fc9cc2e48c", "7002fe1bdd3b48d723141c2a1fc01f80c479b39c",
     "4acc33b3c0bac730f2dc72f413cc553cdb3ea229"),
)


# 089 splits gameplay waterline current from the raw advection grid.
# Meadow calls BedAt with no stream output. Its floor path still returns
# before velocity correction. Only accept the matching four-file revision.
FLOW_HORIZON = "a6d36b71bcabdc332ad53c1f095aa8dff7c5ef8e"
FLOW_WATER = WATERLINE_089


def verify_water(digests, *, corrected=False):
    if tuple(digests) not in ((FLOW_WATER,) if corrected else WATER_REVISIONS):
        raise ValueError("Review changed or mixed creek and waterline inputs")


def verify_sources(root=Path(__file__).resolve().parents[3]):
    def read(name):
        with (root/name).open("rb") as source:
            data = source.read(131073)
        if len(data) > 131072:
            raise ValueError("Oversized source input")
        return data.replace(b"\r\n", b"\n")

    base = "Source/UnwrittenLands/"
    meadow = read(base+"Meadow.cpp")
    digest = sha256(meadow).hexdigest()
    roots = sha256(read(base+"CoastRoots.h")).hexdigest() if digest == SOURCE_SETS["073"][0] else None
    version = source_set(digest, sha256(read(base+"Horizon.h")).hexdigest(), roots)
    corrected = version == "flow7"
    if corrected:
        version = "windward7"  # same tile schedule, separate water provenance below
    if version in ("080", "recipe7", "windward7"):
        # Cross-check the actor's version ceiling with the complete bank
        # and bed inputs, even though the scheduling function is unchanged.
        from Tools.Performance.Meadow.Chance import Trial
        Trial.reviewed(root, smooth_bed=version != "080")
        creek = {"080": "76a662929a5270189ff2be1d43cf51b796faccd2",
                 "recipe7": "d8bb9eaba91d7a61ed1c1eb06e1e03eb947d48af"}
        if version == "windward7":
            verify_water((Trial.bounded(root/base/name)[1] for name in WATER_INPUTS), corrected=corrected)
        else:
            Trial.checked(root/base/"Creek.cpp", creek[version])
    if version in ("074", "076", "077", "080", "recipe7", "windward7"):
        if sha256(read(base+"CoastWake.h")).hexdigest() != "dcfc4882026e730e30f739cda97574899310fbfea8257c5177f7ff994c874a06":
            raise ValueError("Review changed wake dependencies")
        # Same meadow admission code. A held diagonal can change the input route.
        steering = {
            "98af2c0581157e915fe3d33166e9a9dbb0cb26a14388885cacf40391d3428411": "074",
            "b7be8b6210a322392dadf79a2c5f55cc56460e64ce2109d15b491b8b51087f4d": "075",
        }.get(sha256(read(base+"CoastSteering.h")).hexdigest())
        if steering is None:
            raise ValueError("Review changed steering dependencies")
        if version in ("076", "077", "080", "recipe7", "windward7"):
            if steering != "075" or (version != "windward7" and sha256(read(base+"CoastObstacle.h")).hexdigest()
                    != "e8e229f86474d6a6c36435b5c4ed5922377d4589a7256c77487f3fe64f90513a"):
                raise ValueError("Review foam and steering inputs together")
        else:
            version = steering
    a, b = meadow.index(b"void AIsland::UpdateMeadow"), meadow.index(b"void AIsland::AddMeadowTile")
    if sha256(meadow[a:b]).hexdigest() != "3c0f6a485bdebdf9b3e02100f91d15ddbe5553f1179e578b859c3c62f6cd0cfe":
        raise ValueError("Review changed scheduling assumptions")
    for name, digest in (
        ("Tools/Performance/Meadow/MeadowReplay.h", "593a5dab2d35db63d744d92791ba0f9918b0691322d5cf794eec0d9924fa197f"),
        ("Source/UnwrittenLands/Performance/Meadow/TileBudget.h", "74623a68aaf5b482ffedf6fb86f2004333ae4d2c983ce5e8d4c3aafc57d339fe"),
    ):
        if sha256(read(name)).hexdigest() != digest:
            raise ValueError("Recheck 070 replay assumptions against "+name)
    return version


def b05():
    for tick in range(600):
        r = tick % 120
        yield Pose(tick*100_000, 72*min(r, 120-r), 0, 0 if r < 60 else pi, tick > 0 and r % 60 == 0)


def pan():
    for tick in range(97):  # two full turns, non-grid centre
        yield Pose(tick*100_000, -89, -61, tick*pi/24)


def anchors(records, times):
    """Synthetic +X interpolation through sparse settled receipts.

    Host interval lengths use log timestamp deltas distributed uniformly.
    Sky uses the deterministic 60 Hz clock. Neither captures full motion.
    """
    _, x0, y0, _ = records[0]
    yield Pose(0, x0, y0, 0)
    for i, (frame, x, y, _) in enumerate(records[1:], 1):
        start, x0, y0, _ = records[i-1]
        for step in range(1, frame-start+1):
            a = step/(frame-start)
            yield Pose(round(times[i-1]+a*(times[i]-times[i-1])), x0+a*(x-x0), y0+a*(y-y0), 0)


def ratio(n, d):
    return round(n/d, 5) if d else None


def replay(poses, radius=4800, costs=COSTS, latency=200_000, warm=True, predict=True, checkpoints=()):
    poses = iter(poses)
    prev = next(poses, None)
    if prev is None:
        raise ValueError("Empty route")
    stock = Stock(prev, radius, costs)
    shadow = Shadow(latency, warm, predict)
    total = removed = overs = missing_near = missing_far = queue = peak_remove = 0
    peak = len(stock.live)
    audit = sha256()
    counts = [peak] if 0 in checkpoints else []
    frames = 1
    audit.update(repr((prev, sorted(stock.live))).encode("ascii"))
    for now in poses:
        if frames >= MAX_FRAMES or prev.epoch != now.epoch:
            raise ValueError("Split at the frame cap or a world change")
        delta = stock.tick(now)
        shadow.update(prev, now, stock, delta)
        total += len(delta.added)
        removed += len(delta.retired)
        peak_remove = max(peak_remove, len(delta.retired))
        peak = max(peak, len(stock.live))
        queue += bool(delta.waiting)
        overs += delta.elapsed > 1500
        # Regression only, using BudgetReplay.cpp's centre proxies.
        for k in keys(now, max(2750, radius)):
            if k not in stock.live:
                d, ahead = now.relative(k)
                if d <= 2750:
                    missing_near += 1
                elif d <= radius and ahead >= 0:
                    missing_far += 1
        audit.update(repr((now, delta, sorted(stock.live))).encode('ascii'))
        if frames in checkpoints:
            counts.append(len(stock.live))
        prev = now
        frames += 1
    saved = shadow.reused+shadow.hits
    return dict(frames=frames, range_cm=radius, costs_us=costs, assumed_ready_us=latency,
                horizon_us=HORIZON, warm=warm, predict=predict, added=total, retired=removed, peak_live=peak,
                peak_remove=peak_remove, queued_ticks=queue, over_budget=overs,
                near_missing=missing_near, forward_missing=missing_far, counts=counts,
                issued=shadow.issued, hits=shadow.hits, late=shadow.late, cancelled=shadow.cancelled,
                unused_at_end=shadow.issued-shadow.hits-shadow.late-shadow.cancelled,
                invalid=shadow.invalid, warm_hits=shadow.reused, evicted=shadow.evicted,
                expired=shadow.expired, peak_slots=shadow.peak, peak_jobs=shadow.peak_jobs,
                peak_reserved_bytes=shadow.peak*RESERVE, fallback=total-saved,
                preparation_recall=ratio(saved, total), prediction_recall=ratio(shadow.hits, total),
                precision=ratio(shadow.hits, shadow.issued), wasted=shadow.issued-shadow.hits,
                preparation_count=total-saved+shadow.issued, key_trace=audit.hexdigest())


def observations():
    for name, records, times in (
        ("Host", HOST, (0, 904_000, 1_692_000)),
        ("Sky", SKY, [round((r[0]-SKY[0][0])*1e6/60) for r in SKY]),
    ):
        ticks = {r[0]-records[0][0] for r in records}
        yield name, dict(replay(anchors(records, times), checkpoints=ticks), observed=[r[3] for r in records])


def cases():
    yield from observations()
    yield "Pan", replay(pan())
    yield "Pan", replay(pan(), predict=False)
    for radius in (4800, 6200):
        yield "B05", replay(b05(), radius, predict=False)
        for latency, warm in ((200_000, False), (200_000, True), (500_000, True)):
            yield "B05", replay(b05(), radius, latency=latency, warm=warm)
    yield "B05", replay(b05(), 6200, costs=(50, 700, 300))


if __name__ == "__main__":
    verify_sources()
    for route, result in cases():
        print(json.dumps(dict(route=route, **result), sort_keys=True))
