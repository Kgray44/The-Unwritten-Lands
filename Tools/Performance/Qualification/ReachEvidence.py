"""Keep the editor reach experiments out of ordinary paired comparisons."""
import re

from .Capture import exclude_staging

ARMS = {"stock": None, "verify": "-reachverify", "terms": "-reachterms", "audit": "-reachaudit"}
AUDIT = re.compile(r"GENESIS_REACH prepared=1 verify=0 mismatches=0 vertices=68465 bytes=8456 walk_ms=(\d{1,6}\.\d{4})")
STAMP = re.compile(r"GENESIS_REACH count=151 nodes=68465 verify=([01]) mismatches=0 capacity_bytes=(\d{1,8})")
BED = re.compile(r"GENESIS_BED_LAYOUT planned=1 patches=263 nodes=68465 fans=132 indices=802788 scratch_bytes=\d+")
CREEK = re.compile(r"GENESIS_CREEK length_m=219\.20 vertices=68465 tris=21505 reverse=301 ms=(\d{1,6}\.\d{2})")


def require(valid):
    if not valid:
        raise ValueError("Invalid or mixed Windward reach trial")


def control(command, arm, *, shadow_pulse=False, drift_probe=False, meadow_pulse=False, steady=None, classic=False,
            settled=False):
    require(not (classic or settled) or (drift_probe and not shadow_pulse and not meadow_pulse))
    exclude_staging(command, creek_lens=arm is None or drift_probe, shadow_pulse=shadow_pulse,
                    meadow_pulse=meadow_pulse, steady=steady, classic=classic, settled=settled)
    flags = [s.strip('"').lower() for s in command.split()]
    tokens = [t for t in flags if "-reach" in t]
    require(arm is None or arm in ARMS)
    if drift_probe:
        require(arm == "audit")
        require([t for t in flags if "-cloudshadowpulse" in t] == (["-cloudshadowpulse"] if shadow_pulse else []))
        require([t for t in flags if "-creekflow" in t] == ["-creekflowpair"])
        require(not any(t.startswith("-channel") for t in flags))
        for key in ("-creeklenspair", "-cloudmips"):
            require([t for t in flags if key in t] == [key])
    elif arm is not None:
        require(not any(t.startswith(("-creekflow", "-channel")) for t in flags))
    require(tokens == ([] if arm in (None, "stock") else [ARMS[arm]]))


def verify(text, arm, *, shadow_pulse=False, drift_probe=False):
    exclude_staging(text, creek_lens=arm is None or drift_probe, shadow_pulse=shadow_pulse)
    if drift_probe:
        require(arm == "audit" and text.count("GENESIS_BANK_PAIR PASS ") == 1)
    if arm is None:
        require("GENESIS_REACH" not in text)
        return None
    require(arm in ARMS and (drift_probe or "GENESIS_BANK_PAIR" not in text))
    # 047-Pair has three complete builds before the join and capture.
    join = text.index("GENESIS_PAIR joined ")
    stride = 2 if arm == "stock" else 3
    records = []
    for item in re.finditer(r"GENESIS_(?:REACH|BED_LAYOUT|CREEK )[^\r\n]*", text):
        require(len(records) < 3*stride)
        records.append(item)
    require(len(records) == 3*stride and records[-1].end() < join)
    capacities, durations, walks = [], [], []
    for i in range(0, len(records), stride):
        bed, completion, *stamp = (r.group().strip() for r in records[i:i+stride])
        if arm == "audit":
            m = AUDIT.fullmatch(stamp[0])
            require(m and float(m[1]) > 0)
            walks.append(float(m[1]))
            capacities.append(8456)
        elif stamp:
            m = STAMP.fullmatch(stamp[0])
            require(m and int(m[1]) == (arm == "verify"))
            require(8456 <= int(m[2]) <= 28616)
            capacities.append(int(m[2]))
        require(BED.fullmatch(bed))
        end = CREEK.fullmatch(completion)
        require(end and float(end[1]) > 0)
        durations.append(float(end[1]))
    if arm == "audit":
        require(all(elapsed <= total+.005 for elapsed, total in zip(walks, durations)))
        return dict(arm=arm, capacity_bytes=capacities, checked_nodes=None, build_ms=durations, walk_ms=walks)
    return dict(arm=arm, capacity_bytes=capacities, checked_nodes=3*68465 if arm == "verify" else None,
                build_ms=None if arm == "verify" else durations)
