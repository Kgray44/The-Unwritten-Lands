"""Join UE 5.9 Radiance samples by rendered family, view and point. No external dependencies."""
import argparse
from collections import Counter, defaultdict
import json
import math
from pathlib import Path
import re
import statistics


def numbers(value, length):
    result = tuple(map(float, value.split(",")))
    if len(result) != length or not all(map(math.isfinite, result)):
        raise ValueError(f"invalid sample {value!r}")
    return result


def decode(x, y, width, height):
    """Deferred desktop 16-bit UNORM. Output is current minus previous, raster px, Y down."""
    if not 0 <= x <= 65535 or not 0 <= y <= 65535 or int(x) != x or int(y) != y:
        raise ValueError("invalid velocity code")
    if x == 0:  # reserved clear value, camera reprojection may still apply
        return None

    def axis(code, size):
        a = (code - 32767) / (65535 * .2495)
        return a * abs(a) * size / 4

    return axis(x, width), axis(y, -height)


def lead_event(body):
    """Optical invalidation is separate from physical layout continuity."""
    fields = re.findall(r"(\w+)=([^\s]+)", body)
    event = dict(fields)
    if "trackReset" not in event and "screenGap" not in event:
        return None  # historical logs have no optical decision
    required = ("reset", "awake", "trackReset", "screenGap")
    if (len(fields) != len(event) or not all(event.get(k) in ("0", "1") for k in required)
            or not re.fullmatch(r"\d+", event.get("f", ""))
            or not re.fullmatch(r"[1-9]\d*", event.get("id", ""))
            or not all(re.fullmatch(r"[1-9]\d*\.[01]", event.get(k, "")) for k in ("from", "to"))):
        raise ValueError("incomplete or ambiguous lead invalidation")
    for k in required:
        event[k] = int(event[k])
    if (event["reset"] or event["screenGap"]) and not event["trackReset"]:
        raise ValueError("physical reset or screen gap paired across a lead boundary")
    return event


def parse(lines):
    views, points, gpu, buffers = {}, {}, {}, {}
    drops = Counter()
    leads, legacy = {}, False
    for line in lines:
        if "MOTION_LEAD " in line:
            event = lead_event(line.split("MOTION_LEAD ", 1)[1])
            if event is None:
                legacy = True
            elif int(event["f"]):
                index = int(event["f"]), "Lead_"+event["id"]
                if index in leads:
                    raise ValueError(f"ambiguous lead submission {index}")
                leads[index] = event
            continue
        match = re.search(r"\bRAD_(START|VIEW|POINT|GPU|DROP|BUFFER|STOP) (.*)$", line)
        if not match:
            continue
        kind, body = match.groups()
        row = dict(part.split("=", 1) for part in body.split() if "=" in part)
        if kind == "DROP":
            drops[row["reason"]] += 1
            continue
        if kind in ("START", "STOP"):
            continue
        frame = int(row["f"])
        # UE can render several startup families before the first engine tick
        # with identical frame and view IDs. None has a unique predecessor.
        if frame == 0:
            continue
        if kind == "BUFFER":
            table, key = buffers, frame
        elif kind == "VIEW":
            table, key = views, (frame, int(row["key"]))
        else:
            table = gpu if kind == "GPU" else points
            key = frame, int(row["key"]), row["tag"]
        if key in table:
            raise ValueError(f"ambiguous {kind} {key}, analyze one run at a time")
        table[key] = row
    if not views:
        raise ValueError("no RAD_VIEW observations")
    if leads and legacy:
        raise ValueError("mixed legacy and extended lead records")
    if leads:
        for (f, key, tag), point in points.items():
            event = leads.get((f,tag))
            if not event:
                continue  # sleeping frames need not publish
            if int(point["vertex"]) != 48 or "uvReset" not in point:
                raise ValueError(f"missing submitted ring {f}/{tag}")
            if event["trackReset"] and (point["uvReset"] != "1" or point["pair"] != "0" or
                    point.get("uvSourceGap") != "1"):
                raise ValueError(f"lead invalidation lost before observation {f}/{tag}")
            point["lead_event"] = event
    return views, points, gpu, buffers, drops


def configuration(view, buffer):
    p = numbers(view["primary"], 4)[2:]
    s = numbers(view["secondary"], 2)
    o = numbers(view["output"], 4)[2:]
    b = numbers(buffer["size"], 2) if buffer else None
    if min(*p, *s, *o) <= 0:
        raise ValueError("empty view")
    return dict(primary=p, secondary=s, output=o, buffer=b,
                input_pct=[round(100*a/d, 3) for a, d in zip(p, s)],
                equal_pixels=p == s == o == b and numbers(view["target"], 2) == b
                and view["dynamic"] in ("0", "1") and float(view["crop"]) == 1
                and float(view["overscan"]) == 1, **{
                    k: view[k] for k in ("dynamic", "aa", "historyPct", "blur", "blurShow",
                                          "blurQuality", "focus", "dofShow", "dofQuality",
                                          "hdr", "hdrTarget", "mode", "dpi")})


def submitted_shape(point, view):
    """CPU-section check before UV compression. Legacy logs have no submission evidence."""
    if not any(key.startswith("uv") for key in point):
        return None
    try:
        keys = ("uvRequest", "uvBound", "uvReset", "uvViewGap", "uvSourceGap", "uvFinite", "pair")
        flags = [int(point[k]) for k in keys]
        screen, worst = int(point["uvScreenAdvance"]), int(point["uvWorst"])
        peak, target, error = [numbers(point[k], 1)[0] for k in ("uvMaxCm", "uvRefCm", "uvErrCm")]
    except KeyError as missing:
        raise ValueError(f"incomplete submission record {missing}") from missing
    if any(f not in (0, 1) for f in flags) or screen not in (-1, 0, 1):
        raise ValueError("bad submission flags")
    request, bound, reset, view_gap, source_gap, finite, pair = flags
    hem = point["tag"].startswith("Hem")
    count = 3 if hem else 8
    if hem:
        triangle = tuple(map(int, point.get("uvTriangle", "").split(",")))
        if (len(triangle) != 3 or len(set(triangle)) != 3 or min(triangle) < 0
                or max(triangle) >= 2139 or triangle[2] != int(point["vertex"])):
            raise ValueError("invalid hem triangle")
    elif "uvTriangle" in point:
        raise ValueError("triangle on a non-hem point")
    if finite and (peak < 0 or (pair and (min(target, error) < 0 or not 0 <= worst < count))
                   or (not pair and (target, error, worst) != (-1, -1, -1))):
        raise ValueError("invalid submission metrics")
    cuts = [key for key, yes in (("reset", reset), ("view_gap", view_gap),
            ("source_gap", source_gap), ("camera_cut", view["cut"] != "0"), ("unpaired", not pair)) if yes]
    # One micrometre, applied to uncompressed CPU values in centimetres.
    eps = .0001
    if not finite:
        state = "invalid_uv"
    elif not request:
        state = "unexpected_binding" if bound else "control"
    elif not bound:
        state = "material_fallback"
    elif cuts:
        state = "unpaired_nonzero" if peak > eps else "interrupted"
    elif target <= eps:
        state = "stationary" if peak <= eps and error <= eps else "stale_delta"
    elif peak <= eps:
        state = "zero_for_motion"
    elif error > eps:
        state = "mismatch"
    else:
        state = "matched"
    result = dict(state=state, requested=request, bound=bound, breaks=cuts, screen_advance=screen,
                  peak_cm=peak, expected_cm=target, error_cm=error, worst_index=worst)
    if "uvResetClock" in point:
        if not reset or pair or view_gap or not source_gap or view["cut"]!="0":
            raise ValueError("invalid reset visibility clock")
        before,after = numbers(point["uvResetClock"],2)
        result["reset_clock"] = ("unavailable" if min(before,after)<0 else
                                 "unchanged" if before==after else
                                 "advanced" if before<after else "backwards")
        result["reset_times"] = [before,after]
    return result


def observations(views, points, gpu):
    visible = set()
    for key, point in sorted(points.items()):
        frame, view_id, tag = key
        view = views[frame, view_id]
        full = numbers(point["full"], 2)
        rigid = numbers(point["rigid"], 2)
        delta = math.dist(full, rigid)
        row = dict(f=frame, key=view_id, tag=tag, full=full, rigid=rigid, flex=delta,
                   width=float(point["diameter"]), xy=numbers(point["xy"], 2))
        shape = submitted_shape(point, view)
        if shape is not None:
            row["submission"] = shape
        if "lead_event" in point:
            row["lead_event"] = point["lead_event"]
        prior = frame-1, view_id, tag
        status = "missing"
        if key in gpu:
            patch = [numbers(entry, 3) for entry in gpu[key]["patch"].split("|")]
            if len(patch) != 9:
                raise ValueError("incomplete 3x3 readback")
            # Never search the neighbourhood for whichever vector best matches a prediction.
            x, y, depth = patch[4]
            target = numbers(point["z"], 1)[0]
            # Centre of a 0.39 cm radius cylinder vs an interpolated cloth surface.
            tolerance = .8 if tag.startswith("Lead") else 1.5
            row.update(depth_error=depth-target)
            if depth <= 0 or target <= 0 or abs(depth-target) > tolerance:
                status = "depth"
            else:
                visible.add(key)
                prev = points.get(prior, {})
                if (not view_id or view["cut"] != "0" or point["pair"] != "1"
                        or prior not in visible or prev.get("gen") != point["gen"]
                        or prev.get("vertex") != point["vertex"]
                        or prev.get("uvTriangle") != point.get("uvTriangle")
                        or views[prior[:2]]["primary"] != view["primary"]):
                    status = "reset_or_gap"
                else:
                    measurement = decode(x, y, *numbers(view["primary"], 4)[2:])
                    if measurement is None:
                        status = "clear"
                    else:
                        status = "vector"
                        row.update(measured=measurement, full_error=math.dist(measurement, full),
                                   rigid_error=math.dist(measurement, rigid))
        yield dict(status=status, **row)


def quantiles(samples):
    if not samples:
        return None
    seq = sorted(samples)
    return dict(n=len(seq), p50=statistics.median(seq), p95=seq[math.ceil(.95*len(seq))-1],
                p99=seq[math.ceil(.99*len(seq))-1], worst=seq[-1])


def summarize(data, first=0, last=2**64, tag=None):
    views, points, gpu, buffers, drops = data
    configs, groups = Counter(), defaultdict(list)
    times = {}
    for (frame, key), view in views.items():
        if first <= frame <= last:
            config = json.dumps(configuration(view, buffers.get(frame)), sort_keys=True)
            configs[config] += 1
            times[frame] = float(view["time"])
    if not configs:
        raise ValueError("no views within range")
    for row in observations(views, points, gpu):
        if first <= row["f"] <= last and (tag is None or row["tag"] == tag):
            groups[row["key"], row["tag"]].append(row)
    result = {}
    for (key, name), rows in groups.items():
        moving = [r for r in rows if r["flex"] >= .5]
        vectors = [r for r in moving if r["status"] == "vector"]
        result[f"{key}/{name}"] = dict(
            samples=Counter(r["status"] for r in rows),
            projected_ring_px=quantiles([r["width"] for r in rows if r["width"] > 0]),
            flex_at_least_half_px=Counter(r["status"] for r in moving),
            full_error_px=quantiles([r["full_error"] for r in vectors]),
            rigid_error_px=quantiles([r["rigid_error"] for r in vectors]))
        events = [r["lead_event"] for r in rows if "lead_event" in r]
        if events:
            result[f"{key}/{name}"]["lead_events"] = dict(
                observed=len(events), physical=sum(e["reset"] for e in events),
                track=sum(e["trackReset"] for e in events), screen_gap=sum(e["screenGap"] for e in events),
                track_only=sum(e["trackReset"] and not e["reset"] for e in events))
        if any("submission" in r for r in rows):
            def state(r):
                return r.get("submission", {}).get("state", "unobserved")

            matched = [r for r in moving if state(r) == "matched"]
            encoded = [r for r in matched if r["status"] == "vector"]
            result[f"{key}/{name}"]["submission"] = dict(
                states=Counter(map(state, rows)), moving_states=Counter(map(state, moving)),
                breaks=Counter(b for r in rows for b in r.get("submission", {}).get("breaks", ())),
                reset_clocks=Counter(r["submission"].get("reset_clock","unobserved") for r in rows
                                     if "reset" in r.get("submission",{}).get("breaks",())),
                matched_moving_samples=Counter(r["status"] for r in matched),
                matched_moving_screen_advance=Counter(r["submission"]["screen_advance"] for r in matched),
                matched_full_error_px=quantiles([r["full_error"] for r in encoded]),
                matched_rigid_error_px=quantiles([r["rigid_error"] for r in encoded]))
    return dict(views=[dict(count=n, **json.loads(c)) for c, n in configs.items()],
                submission_ms=quantiles([1000*(t-times[f-1]) for f, t in times.items() if f-1 in times]),
                drops_whole_log=drops, tracks=result)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("log", type=Path)
    cli.add_argument("--first", type=int, default=0)
    cli.add_argument("--last", type=int, default=2**64)
    cli.add_argument("--tag")
    cli.add_argument("--rows", action="store_true", help="per-frame JSON lines instead of summary")
    args = cli.parse_args()
    with args.log.open(encoding="utf-8-sig", errors="replace") as stream:
        run = parse(stream)
    if args.rows:
        for record in observations(*run[:3]):
            if args.first <= record["f"] <= args.last and args.tag in (None, record["tag"]):
                print(json.dumps(record, allow_nan=False))
    else:
        print(json.dumps(summarize(run, args.first, args.last, args.tag), indent=2, allow_nan=False))
