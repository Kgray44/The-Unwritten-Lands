"""Compare two sightlines with an optional actual hull hit in one Wildwood visit."""
import argparse
import math
import re
from pathlib import Path


def require(ok, why):
    if not ok:
        raise ValueError(why)


def read(log, require_submerged=False):
    require("Log file closed," in log and not re.search(
        r"Fatal error|: Error:|Ensure condition failed|DRIFT rescue", log), "incomplete or failed process")
    generation = landing = aboard = identity = eye = None
    views, strikes = [], []
    last_time = 0.
    linked = False
    live = False
    for line in log.splitlines():
        if "LogTemp: Display: " not in line:
            continue
        line = line.split("LogTemp: Display: ", 1)[1]
        tag, _, fields = line.partition(" ")
        if tag == "DRIFT":
            action, _, fields = fields.partition(" ")
            tag += "_" + action
        if tag not in {"WOODLAND_RETIRE", "VALLEY_GENESIS", "WOODLAND_BODY", "WOODLAND_STORM",
                       "WOODLAND_VIEW", "WOODLAND_CONTACT", "DRIFT_walk", "DRIFT_transition", "DRIFT_leave"}:
            continue
        d = dict(x.split("=", 1) for x in fields.split() if "=" in x)
        if tag == "VALLEY_GENESIS":
            require(generation is None and d["digest"] == "845b1ddb", "expected one Wildwood visit")
            landing = aboard = None
            live = True
        elif tag == "WOODLAND_STORM":
            require(live and not linked and d["linked"] == "1" and d["standing"] == "876186304598"
                    and d["event"] == "9537249463940356182", "missing original tree pair")
            generation = d["generation"]
            linked = True
        elif tag == "WOODLAND_BODY":
            require(linked and d["installed"] == "1" and d["version"] == "3303"
                    and d["generation"] == generation and int(generation)>int(d["source"])>0
                    and d["stamp"] == "935b84b7db428fe9" and live is True, "wrong installation")
            live = "installed"
        elif tag == "WOODLAND_RETIRE":
            live = False
        elif tag == "DRIFT_walk":
            landing = (d["world"], d["id"])
            aboard = None
        elif tag == "DRIFT_transition":
            seated = (d["attached"], d["role"], d["walk"], d["collision"]) == ("1", "5", "0", "0")
            aboard = d["id"] if seated and landing and landing[1] == d["id"] else None
        elif tag == "DRIFT_leave":
            aboard = None
        elif tag == "WOODLAND_CONTACT":
            require(live == "installed" and d["generation"] == generation and
                    d["stamp"] == "935b84b7db428fe9", "withdrawn or changed body")
            require(d["event"] == "9537249463940356182" and d["form"] == "451" and int(d["item"])>=0,
                    "wrong tree or form")
            key = (d["world"], d["event"], d["item"])
            require(re.fullmatch("[0-9A-F]{32}", key[0]) and int(key[0],16)
                    and (identity is None or key == identity), "wrong world or instance")
            identity = key
            t, bed, z = (float(d[k]) for k in ("t", "bed", "z"))
            require(all(map(math.isfinite, (t, bed, z))) and t >= last_time, "invalid or stale sample")
            last_time = t
            if d["water"]=="dry":
                require(d["surface"]=="none", "dry surface invented")
                submerged = False
            else:
                surface = float(d["surface"])
                require(d["water"] in ("channel","coast") and math.isfinite(surface) and
                        surface>=bed, "unknown water")
                submerged = bed<z<surface
            if d["source"]=="eye":
                require(eye is None and d["craft"]=="0"*32, "ambiguous sightline")
                eye = d
            else:
                require(d["source"]=="hull" and aboard==d["craft"] and landing==(key[0],aboard)
                        and re.fullmatch("[0-9A-F]{32}", aboard) and int(aboard,16), "wrong boat or seat")
                strikes.append(submerged)
        elif tag=="WOODLAND_VIEW":
            require(live=="installed" and eye and all(eye[k]==d[k] for k in ("generation","item","event"))
                    and 0<=float(d["canopy_sun"])<=1 and 0 < float(d["range_cm"]) < math.inf, "unmatched view")
            views.append(int(d["side"]))
            eye = None
    require(eye is None and sorted(views)==[-1,1], "need two opposing views")
    require(not require_submerged or any(strikes), "no submerged strike")
    return dict(tree=identity, views=len(views), hits=len(strikes), submerged_hits=sum(strikes))


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("log", type=Path)
    ap.add_argument("--require-submerged", action="store_true")
    args = ap.parse_args()
    print(read(args.log.read_text(encoding="utf-8-sig",errors="replace"),args.require_submerged))
