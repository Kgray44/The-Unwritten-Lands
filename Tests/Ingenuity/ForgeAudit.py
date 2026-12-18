"""Read-only evidence index for a closed, private IGE03 editor review.

Use only a trusted TestReadForge executable built from the tested source.
Revision and adapter hashes are caller attestations. File digests identify
the supplied binaries, record and captures. No input paths are published.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import re
import struct
import subprocess
import sys
import zlib


BUILD = ("Pinion Phase Aligned Mesh Partial Blocked Clear Contacts Unsupported Turning "
         "Disconnected Restored Resumed Compound Links Slack Chain Unlinked Wrap Belt Unbelted "
         "Copper Open Lit LooseEnd").split()
WIRING = BUILD[-4:]
PIPES = ["Closed", "Quarter", "Wide", "Cut", "Rejoined"]
PIPE_FIELDS = "ok parts sealed opening a_L b_L q_Ls head_m drop_Pa heat_J lift_J balance_J".split()
RESTART = ["Restart", "Continued"]
FIELDS = ("ok parts snap state hits overlap_cm force_N omega ratio light_W source_J heat_J light_J "
          "kinetic_J balance_J loops links path_cm slack_cm wires length_m current_A switch_on").split()
# Native log precision in decimal places.
COMPARE = {"omega": ("omegaRadS", 8), "light_W": ("outputW", 9), "source_J": ("inputJ", 9),
           "heat_J": ("heatJ", 9), "light_J": ("lightJ", 9), "kinetic_J": ("kineticJ", 9),
           "balance_J": ("residualJ", 11)}
SEQUENCE = [f"ForgeSeq-{i:04d}" for i in range(40, 2781, 2)]


class Invalid(Exception):
    pass


def require(ok, reason):
    if not ok:
        raise Invalid(reason)


def digest(path):
    require(path.is_file() and path.stat().st_size > 0, "missing or empty evidence")
    with path.open("rb") as f:
        return hashlib.file_digest(f, "sha256").hexdigest()


def bounded(path, limit):
    require(path.is_file() and 0 < path.stat().st_size <= limit, "file size")
    with path.open("rb") as f:
        data = f.read(limit + 1)
    require(len(data) == path.stat().st_size <= limit, "file changed or oversized")
    return data


def fields(line, keys, enums=None):
    tokens = line.split()
    require([t.partition("=")[0] for t in tokens] == keys, "missing, duplicate or unexpected field")
    out = {}
    for key, token in zip(keys, tokens):
        value = token.partition("=")[2]
        if enums and key in enums:
            require(value in enums[key], "unknown state")
            out[key] = value
        else:
            x = float(value)
            require(math.isfinite(x), "nonfinite measurement")
            out[key] = x
    return out


def pipe_rows(events):
    # Each litre field has six decimals, exactly one integer microlitre.
    # The vessels start on the floor, are lifted once and stay at fixed
    # elevation. The valve and broken seal do no work on the liquid.
    require(len(events) == len(PIPES), "hydraulic event count")
    weight, area, hz = 9806.65, .30, 30
    initial = weight * (.216**2 + .024**2) / (2*area)
    lift = weight * (.216*1.6 + .024*.4)

    def head(a):
        return 1.6 - .4 + (2*a - 240000000)*1e-9/area

    def conductance(opening):
        # 2.8 m at 80 mm bore, two bends, entry, exit and gate.
        if opening == 0:
            return 0.
        k = .025*2.8/.08 + 2*.9 + .5 + 1 + .2 + (4/opening - 1)**2
        return math.pi*.04**2 * math.sqrt(2*9.80665/k)

    def demand(a, rate):
        # Integrate dH/dt = -2 Q/area before whole-microlitre quantization.
        return 1e9*rate/hz * (math.sqrt(head(a)) - rate/(2*area*hz))

    def stroke(a, start, target, ticks, sample):
        # Independent response from time since each key event. The two
        # scripted strokes begin at rest. Never restart from a logged volume.
        for tick in range(ticks):
            def gain(fraction):
                t = 22*(tick+fraction)/hz
                error = (start-target)*(1+t)*math.exp(-t)
                return conductance(target if abs(error) < .0005 else target+error)
            offset = .5/math.sqrt(3)
            rate = (gain(.5-offset)+gain(.5+offset))*.5
            moved = math.floor(demand(a, rate))
            a -= moved
            if tick+1 == sample:
                checkpoint = (a, moved)
        return a, checkpoint

    # Review inputs are applied after ticking the station. At 60 Hz the
    # quarter setting runs from frame 2560 to 2600 and wide until 2680.
    # The joint reopens at 2720. The sub-tick float residual at the two
    # edits is less than one microlitre, retained in the upstream store.
    expected = {"Closed": (216000000, 0)}
    a, expected["Quarter"] = stroke(216000000, 0, 1, 20, (2593-2560)//2)
    a, expected["Wide"] = stroke(a, 1, 4, 40, (2675-2600)//2)
    expected["Cut"] = (a, 0)
    _, expected["Rejoined"] = stroke(a, 4, 4, 21, (2763-2720)//2)

    rows = {}
    previous = 216000000
    for line, label, opening in zip(events, PIPES, (0, 1, 4, 4, 4)):
        name, _, tail = line.partition(" ")
        require(name == label, "wrong hydraulic checkpoint order")
        r = rows[name] = fields(tail, PIPE_FIELDS)
        require(r["ok"] == 1 and r["parts"] == 8 and r["sealed"] == int(name != "Cut") and
                r["opening"] == opening, "pipe assembly or valve state")
        require(0 <= r["a_L"] <= 240 and 0 <= r["b_L"] <= 240 and 0 <= r["q_Ls"] <= 240*hz,
                "hydraulic range")
        a, b = (round(r[key]*1e6) for key in ("a_L", "b_L"))
        require(0 <= a <= previous and a+b == 240000000 and abs(a*1e-6 - r["a_L"]) < 1e-10 and
                abs(b*1e-6 - r["b_L"]) < 1e-10, "tank inventory")
        stored = weight * (a*1e-9*(1.6 + a*1e-9/(2*area)) + b*1e-9*(.4 + b*1e-9/(2*area)))
        residual = initial + r["lift_J"] - stored - r["heat_J"]
        require(abs(r["lift_J"] - lift) <= 5.1e-10 and r["heat_J"] >= 0 and
                abs(r["balance_J"]) < 1e-7 and abs(residual - r["balance_J"]) < 1.1e-9,
                "liquid potential, heat or lift")
        q = r["q_Ls"]
        moved = round(q*1e6/hz)
        require((a, moved) == expected[name], f"gate travel or volume at {name}")
        if name == "Closed":
            require(a == 216000000 and q == 0 and r["heat_J"] == 0, "closed valve")
        elif name == "Cut":
            require(q == 0, "flow continued across broken joint")
        else:
            require(0 < moved <= previous-a and abs(q - moved*hz*1e-6) <= 5.1e-9 and
                    -.000001 <= demand(a+moved, conductance(opening))-moved <= 1.000001,
                    "flow disagrees with gate or available head")
        # The receipt integrates both free surfaces over the accepted step.
        mean = 0. if name == "Cut" else (head(a) + head(a+moved))*.5
        require(abs(r["head_m"] - mean) <= 5.1e-9 and abs(r["drop_Pa"] - weight*mean) <= 5.1e-7,
                "hydraulic head or pressure")
        previous = a
    require(rows["Wide"]["q_Ls"] > rows["Quarter"]["q_Ls"] > 0 and
            0 < rows["Rejoined"]["q_Ls"] < rows["Wide"]["q_Ls"], "gate response or rejoin")
    return rows


def movement(text):
    samples = re.findall(r"INGENUITY MOTION ([^\r\n]+)", text)
    require(len(samples) == 2, "blade and flexible lead samples")
    blade = fields(samples[0], ["blade", "contact_open"])
    lead = fields(samples[1], ["pluck_cm", "pinned", "watts"])
    require(.05 < blade["blade"] < .97 and blade["contact_open"] == 1, "contact before closure")
    require(lead["pluck_cm"] >= .1 and lead["pinned"] == 1 and lead["watts"] > 0, "wired lead response")
    return {**blade, **lead}


def route(text, root, restart, motion):
    require(not re.search(r"Fatal error:|Assertion failed:|Ensure condition failed:|Unhandled Exception:", text, re.I),
            "runtime failure")
    cmds = re.findall(r"LogInit: Command Line: (.+)", text)
    require(len(cmds) == 1 and "Log file closed," in text, "expected one closed editor run")
    cmd = cmds[0].replace('"', '').replace("\\", "/").lower() + " "
    flags = ("-game -SaveToUserDir -WaymarkTest -unattended -RenderOffscreen -IngenuityForge -ForgeReview "
             "-UseFixedTimeStep -FPS=60 -ResX=1280 -ResY=720").lower().split()
    flags += ["-userdir=" + root.as_posix().lower(), "-abslog=" + root.with_suffix(".log").as_posix().lower()]
    require(all(cmd.count(" " + flag + " ") == 1 for flag in flags), "wrong command or private profile")
    require((" -forgerestart " in cmd) == restart and (not motion or " -ingenuitymotion " in cmd),
            "review switches")
    tagged = re.findall(r"INGENUITY (FORGE|PIPE) ([^\r\n]+)", text)
    # Only the original run has pipe captures, immediately before route PASS.
    indices = [i for i, (tag, _) in enumerate(tagged) if tag == "PIPE"]
    end = len(tagged) - 1
    require(indices == ([] if restart else list(range(end-len(PIPES), end))), "hydraulic event placement")
    events = [event for tag, event in tagged if tag == "FORGE"]
    require(events[:1] == ["ready"], "missing assembly station")
    events = events[1:]
    expected = (["file read size=585", "Restart", "invalid refused=2 intact=1", "Continued"]
                if restart else BUILD[:10] + ["file write size=585", "Disconnected", "file read size=585"]
                + BUILD[11:]) + ["route PASS"]
    require(len(events) == len(expected), "wrong event count")
    rows = {}
    for actual, label in zip(events, expected):
        if " " in label:
            require(actual == label, "wrong file, refusal or completion event")
            continue
        name, _, tail = actual.partition(" ")
        require(name == label, "wrong checkpoint order")
        r = rows[name] = fields(tail, FIELDS, {"state": {"FREE", "NEAR", "FIT", "LIMIT", "BLOCK"}})
        require(r["ok"] == 1 and r["snap"] == int(name == "Aligned"), "checkpoint or magnet state")
        require(all(r[k] >= 0 for k in FIELDS if k not in {"ratio", "state", "balance_J"}),
                "negative measurement")
        residual = r["source_J"] - r["heat_J"] - r["kinetic_J"] - r["light_J"]
        require(abs(r["balance_J"]) < 1e-7 and abs(residual - r["balance_J"]) < 2.1e-9, "energy balance")
        count = 1 if name in BUILD[:7] else {"Contacts": 3, "Unsupported": 6, "Compound": 13}.get(name, 8)
        if name in WIRING:
            index = WIRING.index(name)
            require(r["parts"] == 10 and r["loops"] == 1 and r["ratio"] == .5 and
                    r["wires"] == [0, 3, 3, 2][index] and r["switch_on"] == int(index >= 2),
                    "installed wiring")
            require((r["omega"] > 0) == (index != 0) and (r["light_W"] > 0) == (index == 2) and
                    (r["current_A"] > 0) == (index == 2), "open or loaded armature")
            if name == "Lit":
                # Three front-plane leads, 24 cm and 84 cm risers.
                length = (2 * (24 + 84) + 2 * 84 + 70 + 64 + math.hypot(80, 70)) / 100
                require(abs(r["length_m"] - length) < 1e-7 and
                        abs(r["current_A"] * (12.52 + .02 * length) - 1.5 * r["omega"]) < 2e-7,
                        "terminal resistance or speed")
                require(abs(12*r["current_A"]**2 - r["light_W"]) < .05, "midpoint lamp power")
            continue
        require(r["parts"] == count and r["loops"] == int(name in ("Chain", "Belt")), "layout")
        ratio = {"Compound": .25, "Chain": .5, "Belt": .5}.get(name, -.5 if name in
                 ("Turning", "Restored", "Resumed", "Restart", "Continued") else 0.)
        require(r["ratio"] == ratio and (r["light_W"] > 0) == bool(ratio), "drive coupling")
        require((r["omega"] > 0) == (bool(ratio) or name in ("Disconnected", "Unlinked", "Unbelted")),
                "drive motion")
    if not restart:
        require(rows["Phase"]["state"] == rows["Blocked"]["state"] == "BLOCK" and
                rows["Phase"]["hits"] == 1 and rows["Aligned"]["state"] == rows["Mesh"]["state"] == "FIT"
                and rows["Clear"]["state"] in ("NEAR", "FREE") and rows["Contacts"]["hits"] >= 2,
                "placement feedback")
        mesh, partial = rows["Mesh"], rows["Partial"]
        require(mesh["overlap_cm"] == 8 and partial["overlap_cm"] == 4 and partial["state"] == "LIMIT"
                and 0 < partial["force_N"] < mesh["force_N"], "partial engagement")
        links, slack, chain = (rows[k] for k in ("Links", "Slack", "Chain"))
        require(links["links"] == chain["links"] > 0 and slack["links"] == links["links"] + 2
                and slack["slack_cm"] > 6 and abs(slack["slack_cm"] - links["slack_cm"] - 8) < 1e-5
                and abs(chain["path_cm"] - links["path_cm"]) < 1e-5 and chain["path_cm"] > 0,
                "chain preview, tension or installation")
        require(rows["Wrap"]["path_cm"] == rows["Belt"]["path_cm"] > 0
                and rows["Belt"]["links"] == 0, "belt path")
        rows.update(pipe_rows([tagged[i][1] for i in indices]))
    return rows


def replay(trace, rows, pair):
    lines = trace.splitlines()
    require(len(lines) == 11, "incomplete external replay")

    def parse(n, tag, names, enums=None):
        prefix = "FORGE " + tag + " "
        require(lines[n].startswith(prefix), "wrong external replay order")
        return fields(lines[n][len(prefix):], names.split(), enums)

    meta = parse(0, "record", "bytes parts routes valid driven links meshes gear8 inertiaKgM2")
    require(list(meta.values())[:8] == [585, 8, 0, 1, 6, 5, 1, 1] and meta["inertiaKgM2"] > 0, "gear rig")
    mesh = parse(1, "mesh", "a b teethA teethB ratio centresCm overlapCm contactRatio backlashCm "
                 "phaseError capacityNm efficiency")
    require(mesh["teethA"] == 20 and mesh["teethB"] == 40 and mesh["ratio"] == -.5 and
            mesh["overlapCm"] == 4 and mesh["centresCm"] == 60 and mesh["capacityNm"] > 0 and
            mesh["contactRatio"] > 1 and 0 < mesh["efficiency"] <= 1, "saved mesh")
    states = {}
    for n, label, frame in zip((2, 6), pair, (0, 120)):
        s = states[label] = parse(n, "state", "frame turning trip omegaRadS outputW inputJ kineticJ "
                                  "heatJ lightJ residualJ debtS")
        require(s["frame"] == frame and s["turning"] == 1 and s["trip"] == 0, "reader state")
        for key, (field, places) in COMPARE.items():
            require(abs(s[field] - rows[label][key]) <= .51 * 10**-places, "reader disagreement " + label + " " + key)
        for j, (kind, ratio) in enumerate((("gear", 1.), ("gear", -.5), ("generator", -.5)), 1):
            rotor = parse(n+j, "rotor", "frame id kind ratio omegaRadS spinRad", {"kind": {kind}})
            require(rotor["frame"] == frame and rotor["ratio"] == ratio and
                    rotor["omegaRadS"] == ratio * s["omegaRadS"], "reader rotor")
    result = parse(10, "PASS", "frames hz matched maxResidualJ deltaInputJ deltaLightJ deltaHeatJ deltaKineticJ")
    require([result[k] for k in ("frames", "hz", "matched")] == [120, 60, 120] and
            0 <= result["maxResidualJ"] < 1e-7 and result["deltaInputJ"] > result["deltaLightJ"] > 0,
            "reader continuation")
    for k in ("InputJ", "LightJ", "HeatJ", "KineticJ"):
        key = k[0].lower() + k[1:]
        require(abs(states[pair[1]][key] - states[pair[0]][key] - result["delta"+k]) < 1e-9,
                "reader energy delta")
    return dict(record=meta, mesh={k:v for k,v in mesh.items() if k not in ("a", "b")},
                states=states, continuation=result)


def png(path):
    raw = bounded(path, 8 << 20)
    require(len(raw) > 4000 and raw[:16] == b"\x89PNG\r\n\x1a\n\0\0\0\rIHDR" and
            struct.unpack_from(">II", raw, 16) == (1280, 720), "image format or resolution")
    at, pixels = 8, 0
    while at < len(raw):
        n, tag = struct.unpack_from(">I4s", raw, at)
        end = at + 8 + n
        require(end + 4 <= len(raw) and zlib.crc32(memoryview(raw)[at+4:end]) ==
                struct.unpack_from(">I", raw, end)[0], "damaged PNG")
        if tag == b"IDAT":
            pixels += n
        if tag == b"IEND":
            require(end + 4 == len(raw) and n == 0 and pixels > 1000, "empty or appended PNG")
            return hashlib.sha256(raw).hexdigest()
        at = end + 4
    raise Invalid("incomplete PNG")


def clip_info(clip):
    # Count samples on the video track of the local, nonfragmented MP4.
    # This is a container check, not a pixel comparison to the source frames.
    def boxes(data):
        at = 0
        while at < len(data):
            n, tag = struct.unpack_from(">I4s", data, at)
            header = 8
            if n == 1:
                n, header = struct.unpack_from(">Q", data, at+8)[0], 16
            require(header <= n <= len(data)-at, "invalid MP4 box")
            yield tag, data[at+header:at+n]
            at += n

    def get(data, tag):
        found = [v for t, v in boxes(data) if t == tag]
        require(len(found) == 1, "missing or ambiguous MP4 metadata")
        return found[0]

    raw = memoryview(bounded(clip, 128 << 20))
    require(len(get(raw, b"mdat")) > 1000 and len(get(raw, b"ftyp")) >= 8, "empty MP4")
    counts = []
    for tag, track in boxes(get(raw, b"moov")):
        if tag != b"trak":
            continue
        media = get(track, b"mdia")
        if get(media, b"hdlr")[8:12] == b"vide":
            table = get(get(media, b"minf"), b"stbl")
            size, count = struct.unpack_from(">II", get(table, b"stsz"), 4)
            require(size or len(get(table, b"stsz")) == 12 + count*4, "truncated video table")
            counts.append(count)
    require(counts == [len(SEQUENCE)], "wrong video sample count")
    return hashlib.sha256(raw).hexdigest()


def profile(root, restart, clip, reader):
    require(root.is_dir() and re.fullmatch(r"IGE03-Forge-[0-9]{8}-[0-9]{6}", root.name), "private profile")
    log = root.with_suffix(".log")
    data = bounded(log, 64 << 20)
    rows = route(data.decode("utf-8-sig", errors="replace"), root, restart, bool(clip))
    saved = root/"Saved"
    record = saved/"Assembly.igf"
    require(list(root.rglob("Assembly.igf")) == [record] and record.resolve().is_relative_to(root), "record location")
    raw = bounded(record, 585)
    require(len(raw) == 585 and raw[:8] == b"IGF3\x01\x01\x08\0" and
            struct.unpack_from("<II", raw, 8) == (0x49474633, 0x42454433) and
            zlib.crc32(raw[:-4]) == int.from_bytes(raw[-4:], "little"), "record identity or CRC")
    trace = subprocess.run([str(reader), str(record)], stdin=subprocess.DEVNULL, capture_output=True,
                           timeout=15, check=True)
    require(not trace.stderr and len(trace.stdout) < 8192, "reader diagnostics")
    pair = RESTART if restart else ["Restored", "Resumed"]
    external = replay(trace.stdout.decode("ascii"), rows, pair)
    require(raw == bounded(record, 585), "record changed during readback")

    shots = saved/"Screenshots"
    labels = ["Forge-"+s for s in rows if s not in PIPES]
    pipes = ["Pipe-"+s for s in rows if s in PIPES]
    for pattern, names in [("Forge-*.png", labels), ("Pipe-*.png", pipes), ("ForgeSeq-*.png", SEQUENCE)]:
        found = list(root.rglob(pattern))
        if names is SEQUENCE and not restart and not clip:
            continue
        expected = [] if names is SEQUENCE and restart else names
        require(set(found) == {shots/(n+".png") for n in expected} and
                all(p.resolve().is_relative_to(root) for p in found), "missing, extra or misplaced captures")
    stills = {n: png(shots/(n+".png")) for n in labels+pipes}
    require(stills[labels[0]] != stills[labels[-1]], "identical start and finish")
    result = dict(run=root.name, log_sha256=hashlib.sha256(data).hexdigest(),
                  checkpoint_sha256=hashlib.sha256(raw).hexdigest(), checkpoints=rows,
                  external_replay=external, local_png_sha256=stills)
    if not restart:
        result["movement"] = movement(data.decode("utf-8-sig", errors="replace"))
    if clip:
        sequence = hashlib.sha256()
        for name in SEQUENCE:
            sequence.update(bytes.fromhex(png(shots/(name+".png"))))
        result["motion"] = dict(frame_range=[40, 2780, 2], simulation_hz=60, frames=len(SEQUENCE),
                                ordered_png_hashes_sha256=sequence.hexdigest(), local_clip_sha256=clip_info(clip))
    require(result["log_sha256"] == digest(log), "log changed during audit")
    return result


def index(root, revision, overlay, module, reader, restart=None, clip=None):
    require(all(re.fullmatch("[0-9a-f]{40}", v) for v in (revision, overlay)), "full commit hashes required")
    require(module.suffix.lower() == ".dll" and reader.suffix.lower() == ".exe", "explicit DLL and reader required")
    root, reader = root.resolve(strict=True), reader.resolve(strict=True)
    module_hash, reader_hash = digest(module), digest(reader)
    if restart:
        first = restart.resolve(strict=True)
        require(first.name < root.name and not (root/"Saved"/"Assembly.igf").samefile(first/"Saved"/"Assembly.igf"),
                "expected a later separate profile with a copy of the record")
        original = profile(first, False, clip, reader)
        result = profile(root, True, None, reader)
        require(original["checkpoint_sha256"] == result["checkpoint_sha256"], "different assembly bytes")
        for before, after in zip(("Restored", "Resumed"), RESTART):
            require(original["checkpoints"][before] == result["checkpoints"][after], "restart disagreement")
        result["first_run"] = original["run"]
        result["first_log_sha256"] = original["log_sha256"]
        result["first_movement"] = original["movement"]
        result["invalid"] = dict(refused=2, intact=True)
        if clip:
            result["first_motion"] = original["motion"]
    else:
        result = profile(root, False, clip, reader)
    require(module_hash == digest(module) and reader_hash == digest(reader), "binary changed during audit")
    result.update(engineering=revision, private_ui=overlay, module_sha256=module_hash, reader_sha256=reader_hash)
    return result


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", type=Path)
    parser.add_argument("revision")
    parser.add_argument("overlay")
    parser.add_argument("dll", type=Path)
    parser.add_argument("external_reader", type=Path)
    parser.add_argument("--restart", type=Path, metavar="FIRST_PROFILE")
    parser.add_argument("--clip", type=Path)
    args = parser.parse_args()
    try:
        evidence = index(args.profile, args.revision, args.overlay, args.dll, args.external_reader, args.restart, args.clip)
        print(json.dumps(evidence, indent=2, allow_nan=False))
    except Invalid as exc:
        sys.exit("Forge audit failed: " + str(exc))
    except (OSError, ValueError, struct.error, subprocess.SubprocessError) as exc:
        sys.exit("Forge audit failed: " + type(exc).__name__)
