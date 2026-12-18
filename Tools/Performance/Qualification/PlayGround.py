"""Check same-package Windward terrain equality before admitting a timing pair."""
import argparse
import json
from pathlib import Path
import re

from .PlayEvidence import observations, require
from .PlayRoute import read


def parse(text, mode):
    require(mode in ("verify", "verify-reuse", "cost", "cost-reuse"), "Ground mode")
    reuse = mode.endswith("-reuse")
    markers = re.findall(r"GENESIS_REUSE_SHORE (.*)", text)
    require(markers == (["version=7 vertices=66049"] if reuse else []), "Shore reuse activation")
    lines = re.findall(r"GENESIS_GROUND_(.*)", text)
    require(len(lines) == 1, "One standalone ground probe")
    if mode.startswith("verify"):
        match = re.fullmatch(r"CHECK stage=1 ground=([A-F0-9]{40}) sea=([A-F0-9]{40}) body=3", lines[0])
        require(match and match[1] != match[2] and all(len(set(k)) > 1 for k in match.groups()),
                "Ground check, section keys or physics state")
        return dict(keys=match.groups())
    fields = ("hash_ms", "register_ms", "section_ms", "soil_ms", "body_registered",
              "body_section", "bytes_section", "bytes_ocean", "bytes_populate", "scope_ms")
    pattern = "COST stage=1 " + " ".join(k+(r"=(\d{1,7}\.\d{4})" if k.endswith("_ms")
                                       else r"=(\d{1,10})") for k in fields)
    match = re.fullmatch(pattern, lines[0])
    require(match, "Ground cost fields")
    result = {k: (float if k.endswith("_ms") else int)(v) for k,v in zip(fields, match.groups())}
    require(0 <= result["body_registered"] <= 3 and result["body_section"] == 3 and
            all(0 < result[k] <= 1<<30 for k in fields if k.startswith("bytes_")) and
            all(result[k] > 0 for k in ("hash_ms", "register_ms", "section_ms", "scope_ms")),
            "Allocation snapshot or physics state")
    return result


def check(root, labels):
    require(len(labels) in (2, 4) and len(set(labels)) == len(labels), "Verify pair then optional cost pair")
    result = []
    identity = None
    ids = set()
    for i, label in enumerate(labels):
        data = observations(root, label, ground=True)
        evidence = root / "Evidence"
        record = read(evidence / (label+".json"))
        mode = record["args"]["probe"]
        require((i < 2) == mode.startswith("verify") and data["route"] == "boot" and
                not data["checks"]["issues"] and data["ac"] is True, "Route or order")
        identity_here = (record["args"]["slot"], data["source_sha"], data["profile"], data["controls"])
        if not i:
            identity = identity_here
        require(identity == identity_here and data["capture_id"] not in ids, "Mixed package, setup or capture")
        ids.add(data["capture_id"])
        item = parse((evidence / (label+".log")).read_text(encoding="utf-8", errors="replace"), mode)
        if i >= 2:
            require(record["started"] > max(r["finished"] for r in result[:2]), "Verify before timing")
            stages = data["stages"]["map_components_ms"]
            require(all(v and v > 0 for v in stages.values()) and
                    stages["sample"] >= stages["creek"] and item["scope_ms"]+.01 >= stages["island"]
                    and stages["collision"]+.01 >= item["section_ms"]+item["soil_ms"],
                    "Inconsistent nested island timings")
            item["components_ms"] = stages
            item["sample_less_creek_ms"] = stages["sample"]-stages["creek"]
        result.append(dict(mode=mode, label=label, finished=record["started"]+record["elapsed"], **item))
        if i == 1:
            require({r["mode"] for r in result} == {"verify", "verify-reuse"} and
                    result[0]["keys"] == result[1]["keys"], "Mismatch in ground or sea section")
    if len(labels) == 4:
        require({r["mode"] for r in result[2:]} == {"cost", "cost-reuse"}, "Need opposite cost arms")
    return dict(source_sha=identity[1], sections_equal=True, probes=result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("labels", nargs="+")
    args = parser.parse_args()
    print(json.dumps(check(args.root, args.labels), allow_nan=False))
