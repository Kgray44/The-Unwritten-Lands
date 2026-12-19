"""Check RQ03 front-board continuity using a control log and optionally a matched trial.

Checks the recorded geometry and render tracks. Check the Core lease outcome
separately before crediting a run. Neither timing nor visual quality is inferred.
"""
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
        fields = re.findall(r"(\w+)=([^\s]+)", data)
        row = dict(fields)
        required = ("from", "to", "reset", "awake") if kind == "LEAD" else ("fromSlot", "toSlot", "retained")
        if len(row) != len(fields) or not all(k in row for k in ("f", "id", *required)):
            raise ValueError(f"incomplete or ambiguous {kind} record")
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
    if [len(events[f]) for f in edits] != [1, 2, 3, 4, 5, 6, 7, 3, 7]:
        raise ValueError("expected seven successive installations, deletion and Undo")
    edit_frames = tuple(edits[-3:])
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
    # Legacy logs have no rebind telemetry. Once present, require every ID
    # on every edit, including the six earlier layouts and the restored leads.
    if transfers and set(transfers) != set(edits):
        raise ValueError("incomplete or unexpected rebind frames")
    live = []
    expected_layout = dict(zip(edits, [ids[:n] for n in range(1, 8)] + [list(kept), ids]))
    for f, rows in sorted(events.items()):
        if f in expected_layout:
            old, live = live, expected_layout[f]
            if list(rows) != live:
                raise ValueError(f"unexpected installation order at {f}")
            if transfers and list(transfers[f]) != live:
                raise ValueError(f"incomplete or misordered rebind layout at {f}")
            for dst, i in enumerate(live):
                reset = rows[i][1]
                if not transfers:
                    if not reset:
                        raise ValueError(f"missing rebind for continuous lead {f}/{i}")
                    continue
                src, slot, retained = transfers[f][i]
                prior = old.index(i) if i in old else -1
                if (src, slot) != (prior, dst):
                    raise ValueError(f"misbound lead {f}/{i}")
                # A recreated wire may regain its ID but never its old history.
                # The control resets even retained leads in unchanged slots.
                if (prior < 0 and retained) or (not retained and not reset) or (
                        prior != dst and retained and reset):
                    raise ValueError(f"invalid retention or reset {f}/{i}")
        for i, (posts, _, _) in rows.items():
            if i not in live or posts != before[i]:
                raise ValueError(f"orphan or changed lead {f}/{i}")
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
    # The control resets history at edits. Compare unjittered projected
    # centrelines directly, never interpret a reset as zero velocity.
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
            if model.transfers:
                # Cross-check the actual render pair against game-thread claims.
                # No deleted tag should survive. Restored tags start unpaired.
                for i in model.installed:
                    tag = f"Lead_{i}"
                    point = points.get((f, key, tag))
                    if delete <= f < undo and i not in model.survivors:
                        if point:
                            raise ValueError(f"stale deleted track {f}/{i}")
                        continue
                    if not point or int(point["vertex"]) != 48:
                        raise ValueError(f"missing rendered lead {f}/{i}")
                    if f == start-1:
                        continue
                    prior = points.get((f-1, key, tag))
                    reset = f == start and model.leads[f][i][1]
                    same = prior is not None and prior["gen"] == point["gen"]
                    expected_pair = not reset
                    if flag(point, "pair") != expected_pair or same != expected_pair:
                        raise ValueError(f"render history disagrees with edit {f}/{i}")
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
    return dict(frames=model.frames, layout=model.installed, settings=settings[0], events=result,
                rebind_records=sum(map(len, model.transfers.values())))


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
                rebind_records=[control["rebind_records"], candidate["rebind_records"]],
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
