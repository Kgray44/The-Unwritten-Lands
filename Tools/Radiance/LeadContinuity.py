"""Check RQ03 front-board continuity. Supply a complete review log and optionally a matched trial."""
from collections import defaultdict
from dataclasses import dataclass
from pathlib import Path
import argparse
import json
import math
import re
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tests" / "Equipment"))
from RadianceWalk import check_actions
import Motion


def flag(row, field):
    if row[field] not in ("0", "1"):
        raise ValueError(f"invalid {field}")
    return int(row[field])


@dataclass
class Board:
    installed: dict
    survivors: dict
    frames: tuple
    leads: dict
    transfers: dict


def board(text):
    # The same scripted command sequence also removes a lamp later. Stop before the first side view.
    check_actions("RQ03", text)
    front = text.split("BENCH_REVIEW command=BenchSide ", 1)[0]
    events = defaultdict(dict)
    transfers = defaultdict(dict)
    for kind, data in re.findall(r"\bMOTION_(LEAD|REBIND) ([^\r\n]+)", front):
        row = dict(re.findall(r"(\w+)=([^\s]+)", data))
        f, i = int(row["f"]), int(row["id"])
        rows = (events if kind == "LEAD" else transfers)[f]
        if i <= 0 or f < 0 or i in rows:
            raise ValueError(f"invalid or duplicate {kind} {f}/{i}")
        if kind == "LEAD":
            ends = row["from"], row["to"]
            if any(not re.fullmatch(r"[1-9]\d*\.[01]", post) for post in ends):
                raise ValueError(f"invalid terminal pair {ends}")
            rows[i] = (ends, flag(row, "reset"), flag(row, "awake"))
        else:
            rows[i] = (int(row["fromSlot"]), int(row["toSlot"]), flag(row, "retained"))

    # A retarget emits a complete ordered group, including sleeping spans.
    # Sparse refreshes in between must never masquerade as a shorter layout.
    edits = [f for f, group in sorted(events.items())
             if any(reset for _, reset, _ in group.values()) or transfers.get(f)]
    seven = [f for f in edits if len(events[f]) == 7]
    if len(seven) != 2:
        raise ValueError("expected seven leads before deletion and after Undo")
    edit_frames = tuple(f for f in edits if f >= seven[0])
    if len(edit_frames) != 3 or edit_frames[-1] != seven[1]:
        raise ValueError("ambiguous edit groups")
    install, delete, undo = edit_frames
    layouts = [{i: v[0] for i, v in events[f].items()} for f in edit_frames]
    before, kept, after = layouts
    ids = list(before)
    if list(kept) != ids[2::2] or list(before.items()) != list(after.items()):
        raise ValueError("wrong surviving IDs, slot order or restored terminals")
    # Match generator -> switch, switch -> main lamp, main lamp -> generator,
    # then the two extra branches with their reversed wiring order.
    g, s = [p.split(".")[0] for p in before[ids[0]]]
    bulbs = [before[ids[1]][1].split(".")[0], before[ids[3]][0].split(".")[0],
             before[ids[5]][0].split(".")[0]]
    if len(set([g, s, *bulbs])) != 5:
        raise ValueError("expected distinct generator, switch and lamps")
    a, b, c = bulbs
    expected = [(g+".0", s+".0"), (s+".1", a+".0"), (a+".1", g+".1"),
                (b+".0", s+".1"), (g+".1", b+".1"), (c+".0", s+".1"), (g+".1", c+".1")]
    if list(before.values()) != expected:
        raise ValueError("unexpected RQ03 post topology")
    for f, rows in events.items():
        if f < install:
            continue
        live = kept if delete <= f < undo else before
        for i, (posts, _, _) in rows.items():
            if i not in live or posts != before[i]:
                raise ValueError(f"orphan or changed lead {f}/{i}")
    if any(f >= install and f not in (delete, undo) for f in transfers):
        raise ValueError("unexpected survivor transfer outside an edit")
    for f, old, new in ((delete, before, kept), (undo, kept, after)):
        moves = transfers.get(f, {})
        if moves and moves.keys() != kept.keys():
            raise ValueError(f"incomplete survivor transfers at {f}")
        for i, (src, dst, _) in moves.items():
            if (src, dst) != (list(old).index(i), list(new).index(i)):
                raise ValueError(f"misbound survivor {f}/{i}")
    return Board(before, kept, edit_frames, events, transfers)


def measure(text):
    model = board(text)
    views, points, gpu, buffers, _ = Motion.parse(text.splitlines())
    hosts = {}
    for data in re.findall(r"\bMOTION_HOST ([^\r\n]+)", text):
        row = dict(re.findall(r"(\w+)=([^\s]+)", data))
        f = int(row["f"])
        if f in hosts:
            raise ValueError(f"duplicate camera {f}")
        hosts[f] = row
    _, delete, undo = model.frames
    result, settings = {}, []
    if undo-delete < 9:
        raise ValueError("insufficient separation between delete and Undo")
    # The render history deliberately resets at edits. Compare unjittered
    # projected centrelines directly, never interpret a reset as zero velocity.
    for phase, start in (("delete", delete), ("undo", undo)):
        rows = {}
        window = range(start-1, start+9)
        view_keys = [key for f, key in views if f in window]
        if len(view_keys) != len(window) or len(set(view_keys)) != 1 or not view_keys[0]:
            raise ValueError(f"{phase} needs one continuous view")
        key = view_keys[0]
        for f in window:
            view = views[f, key]
            host = hosts[f]
            if view["cut"] != "0" or host["view"] != "1":
                raise ValueError(f"lost fixed workshop camera at {f}")
            settings.append({**{k: view[k] for k in (
                "primary", "secondary", "output", "target", "method", "dynamic", "aa",
                "historyPct", "historySamples", "blur", "blurMax", "blurShow", "blurQuality",
                "fov", "focus", "iris", "dofShow", "dofQuality", "evBias", "scale", "crop",
                "overscan", "dpi", "mode", "hdr", "hdrTarget", "format", "gamut")},
                **{k: host[k] for k in ("yaw", "trial", "saved", "reduced")},
                "buffer": buffers[f]["size"], "bufferFormat": buffers[f]["format"]})
        for i, ends in model.survivors.items():
            tag = f"Lead_{i}"
            coords, covered = [], 0
            for f in window:
                point = points.get((f, key, tag))
                if not point or int(point["vertex"]) != 48:
                    raise ValueError(f"missing ring {f}/{i}")
                x, y = Motion.numbers(point["xy"], 2)
                l, t, w, h = Motion.numbers(views[f, key]["primary"], 4)
                target = Motion.numbers(point["z"], 1)[0]
                if not (l <= x < l+w and t <= y < t+h and target > 0):
                    raise ValueError(f"off-screen ring {f}/{i}")
                coords.append((x, y))
                if pixel := gpu.get((f, key, tag)):
                    patch = pixel["patch"].split("|")
                    if len(patch) != 9:
                        raise ValueError("incomplete readback")
                    depth = Motion.numbers(patch[4], 3)[2]
                    covered += int(depth > 0 and abs(depth-target) <= .8)
            _, reset, awake = model.leads[start][i]
            transfer = model.transfers.get(start, {}).get(i)
            rows[i] = dict(posts=ends, reset=reset, awake=awake,
                           retained=transfer[2] if transfer else None,
                           jump_px=math.dist(coords[0], coords[1]),
                           peak_from_prior_px=max(math.dist(coords[0], q) for q in coords[1:]),
                           depth_matches_of_10=covered, prior_xy=coords[0])
        result[phase] = rows
    if any(v != settings[0] for v in settings):
        raise ValueError("render settings or camera changed across edit windows")
    return dict(frames=model.frames, layout=model.installed, settings=settings[0], events=result)


def compare(control, candidate):
    if any(control[k] != candidate[k] for k in ("frames", "layout", "settings")):
        raise ValueError("unmatched route, endpoints or render settings")
    changes = []
    for phase, rows in control["events"].items():
        for i, old in rows.items():
            new = candidate["events"][phase][i]
            if phase == "delete" and math.dist(old["prior_xy"], new["prior_xy"]) > .5:
                raise ValueError(f"different initial projection for {i}")
            changes.append(dict(phase=phase, id=i, posts=old["posts"],
                retained=[old["retained"], new["retained"]], reset=[old["reset"], new["reset"]],
                awake=[old["awake"], new["awake"]], depth_matches=[old["depth_matches_of_10"], new["depth_matches_of_10"]],
                jump_px=[old["jump_px"], new["jump_px"]],
                peak_px=[old["peak_from_prior_px"], new["peak_from_prior_px"]]))
    return dict(frames=control["frames"], settings=control["settings"], changes=changes,
                candidate_retained_all=all(r["retained"][1] == 1 for r in changes),
                explicit_retention_contrast=all(r["retained"] == [0, 1] for r in changes))


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("control", type=Path)
    cli.add_argument("candidate", type=Path, nargs="?")
    args = cli.parse_args()
    try:
        report = measure(args.control.read_text(encoding="utf-8-sig", errors="replace"))
        if args.candidate:
            report = compare(report, measure(args.candidate.read_text(encoding="utf-8-sig", errors="replace")))
        print(json.dumps(report, indent=2, allow_nan=False))
    except (KeyError, ValueError, OSError) as error:
        cli.error(f"unusable RQ03 evidence ({error})")
