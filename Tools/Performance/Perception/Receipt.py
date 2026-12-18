"""Read a closed, settled Wren diagnostic pair. No O10 timing arm is relaxed."""
import argparse
import csv
import json
import re
from pathlib import Path

from Tools import FrameAudit
from Tools.Performance.Atmosphere import Opening
from Tools.Performance.Observatory import ViewEvidence
from Tools.Performance.Qualification import Pair, Capture
from . import KeyReceipt, StageReceipt, PlantReceipt, Windward

TAG = "GENESIS_PERCEPTION"
ROW = re.compile(TAG + r" role=(host|peer) n=(\d{1,4}) empty=(\d{1,4}) components=(\d{1,7}) "
                 r"instances=(\d{1,16}) potential=(\d{1,7}) outside=(\d{1,7}) unknown=(\d{1,7}) "
                 r"total_us=(\d{1,13}\.\d{6}) max_us=(\d{1,13}\.\d{6})")


def require(ok):
    if not ok:
        raise ValueError("Missing, ambiguous or inconsistent perception diagnostic")


def control(line, enabled, keys=False, stages=False, plants=False):
    # Remove only the requested diagnostics from the exact settled Wren line.
    ViewEvidence.control(line, True)
    tokens = line.removesuffix('"').split(" ")
    tokens.remove("-ViewAudit")
    if plants:
        require(stages)
        tokens.remove("-PerceptionPlants")
    if stages:
        require(keys)
        tokens.remove("-PerceptionStages")
    if keys:
        require(enabled)
        tokens.remove("-PerceptionKeys")
    if enabled:
        tokens.remove("-PerceptionAudit")
    Opening.wren_control(" ".join(tokens), settled=True)


def verify(text, header, rows, enabled, keys=False, stages=False, plants=False, *, windward_v7=False):
    require((enabled or not keys) and (keys or not stages) and (stages or not plants))
    if windward_v7:
        require(enabled)
        Windward.roles(text)
    else:
        require(not re.search(Windward.WORLD+"|GENESIS_CHANNEL_ROCK", text, re.I))
    cameras = ViewEvidence.verify(text, header, rows, True)
    matches = list(re.finditer(TAG+r"[^\r\n]*", text, re.I))
    require(len(matches) == (2 if enabled else 0))
    result = dict(cameras=cameras, mode="hidden" if enabled else "views_only")
    for role, entry in zip(("host", "peer"), matches):
        require(text.index("Capture Stop requested") < entry.start() <
                text.index("GENESIS_VIEW_AUDIT role=host"))
        parts = ROW.fullmatch(entry.group().strip())
        require(parts and parts[1] == role)
        n, empty, components, instances, potential, outside, unknown = map(int, parts.groups()[1:8])
        total, peak = map(float, parts.groups()[8:])
        require(n == cameras["samples_each"] and 0 <= empty <= n)
        require(n-empty <= components <= (n-empty)*512 and potential+outside+unknown == components)
        require(components <= instances <= components*(2**31-1))
        require(peak <= total and total <= n*peak+(n+1)*.00000051)
        result[role] = dict(rows=n, empty=empty, component_samples=components, instance_samples=instances,
                            potential_bounds=potential, outside_bounds=outside, unknown_bounds=unknown,
                            observed_us=total, mean_us=total/n, max_us=peak,
                            submitted=None, visible=None, indirect=None, gpu_bytes=None, avoided_work=None)
    KeyReceipt.verify(text, keys, matches, result)
    StageReceipt.verify(text, stages, matches, result)
    PlantReceipt.verify(text, plants, matches, result)
    if keys:
        result["mode"] = "plants" if plants else "stages" if stages else "keys"
    return result


def read_profile(stream, uid, enabled, keys_enabled=False, stages=False, plants=False):
    # Reuse FrameAudit's late-header parser. This paired observer has both
    # creek and view probes and is deliberately ineligible for O10 read_csv.
    footer = []

    def lines():
        cells = 0
        for i, line in enumerate(iter(lambda: stream.readline(1 << 20), "")):
            cells += line.count(",")+1
            require(len(line) < 1 << 20 and i <= 20002 and cells <= 4_000_000)
            if line.startswith("[HasHeaderRowAtEnd]"):
                footer.extend(next(csv.reader([line])))
            yield line

    source = lines()
    header, rows, _ = FrameAudit.capture(source)
    require(not any(line.strip() for line in source))
    require(10 < len(rows) <= 3000 and header.count("EVENTS") == 1)
    require(all(len(row) <= len(header) and not Capture.SHOT.search(row[0]) for row in rows))
    keys = [s.lower() for s in footer]
    for key in ("[csvid]", "[commandline]", "[csvmaxfilebytesreached]"):
        require(keys.count(key) == 1 and keys.index(key)+1 < len(keys))
    i = keys.index("[commandline]")
    require(keys.index("[csvid]")+1 < i and keys.index("[csvmaxfilebytesreached]")+1 < i)
    require(keys[keys.index("[csvid]")+1] == uid.lower() and
            keys[keys.index("[csvmaxfilebytesreached]")+1] == "0")
    control(",".join(footer[i+1:]), enabled, keys_enabled, stages, plants)
    return header, rows


def read(log, profile, enabled=True, *, keys=False, stages=False, plants=False, windward_v7=False,
         waterline=False):
    def stamp(path):
        stat = path.stat()
        return stat.st_dev, stat.st_ino, stat.st_size, stat.st_mtime_ns

    require((enabled or not windward_v7) and (not waterline or windward_v7))
    original = stamp(log), stamp(profile)
    require(original[0][2] <= 64 << 20 and original[1][2] <= 32 << 20)
    uid, scene = Pair.evidence(log, view_audit=True, wren=True, settled=True, reach="audit",
                               creek_lens=True, drift_probe=True, outlet_saved=True, windward_v7=windward_v7)
    require(scene["recipe"] == (7 if windward_v7 else 5) and scene["quality_groups"] == [2]*5)
    if windward_v7:
        require(scene["outlet"]["rock_records"] == (3 if waterline else 0))
        jets = scene["post_capture_jet"]
        require(jets and all("foam_join" in jets[role] for role in ("host", "peer")))
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    command, = re.findall(r"LogInit: Command Line: (.*)", text)
    control(command, enabled, keys, stages, plants)
    with profile.open(encoding="utf-8-sig", newline="") as stream:
        header, rows = read_profile(stream, uid, enabled, keys, stages, plants)
    require(original == (stamp(log), stamp(profile)))
    records = [(int(i), key) for key, i in re.findall(
        r'CSVEvent "Cmd: ((?:Input\.|CsvProfile)[^"]+)" \[Frame (\d+)\]', text)]
    Opening.markers(rows, records)
    result = verify(text, header, rows, enabled, keys, stages, plants, windward_v7=windward_v7)
    if windward_v7:
        result["windward"] = dict(recipe=7, builds_checked=scene["outlet"]["builds_checked"])
        if waterline:
            result["windward"]["rock_records"] = 3
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("profile", type=Path)
    parser.add_argument("--windward-v7", action="store_true",
                        help="Require three v7 builds and both live Wren observer identities")
    parser.add_argument("--waterline", action="store_true",
                        help="Require the 086 fitted rock in each of the three v7 builds")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--views-only", action="store_true")
    mode.add_argument("--keys", action="store_true")
    mode.add_argument("--stages", action="store_true")
    mode.add_argument("--plants", action="store_true")
    args = parser.parse_args()
    if args.waterline and not args.windward_v7:
        parser.error("Waterline requires --windward-v7")
    if args.windward_v7 and args.views_only:
        parser.error("Windward v7 requires the perception observer")
    print(json.dumps(read(args.log, args.profile, not args.views_only,
                          keys=args.keys or args.stages or args.plants, stages=args.stages or args.plants,
                          plants=args.plants, windward_v7=args.windward_v7, waterline=args.waterline), indent=2))
