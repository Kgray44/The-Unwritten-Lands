"""Print a compact public index of a closed private editor run. No paths, IDs or raw media."""
import argparse
import contextlib
import hashlib
import io
import json
import math
from pathlib import Path
import re

import Audit
import FieldAudit


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def rows_from(samples, allowed):
    rows = {}
    for label, sample in samples.items():
        # Whitelist the measurements so future log extensions stay private.
        rows[label] = {k: v for k, v in sample.items() if k in allowed}
        if not rows[label] or not all(math.isfinite(x) for x in rows[label].values()):
            raise ValueError("invalid measurements")
    return rows


def index(root, revision, overlay, module, clip):
    if not re.fullmatch(r"IGE02-(Review|Field)-\d{8}-\d{6}",root.name):
        raise ValueError("unrecognized run")
    if not re.fullmatch(r"[a-f0-9]{40}",revision) or not re.fullmatch(r"[a-f0-9]{40}",overlay):
        raise ValueError("full tested revision and private adapter hashes required")
    log = root.with_suffix(".log")
    text = log.read_text(encoding="utf-8-sig",errors="replace")
    result = dict(run=root.name, engineering=revision, private_ui=overlay,
                  module_sha256=digest(module), log_sha256=digest(log))
    if root.name.startswith("IGE02-Field-"):
        shots = FieldAudit.audit(text,root)
        allowed = "upper_L rpm watts a_W b_W c_W battery_J wind_mps residual_J hz return_L_s motor_W"
        result["checkpoints"] = rows_from(shots,set(allowed.split()))
        names = ["Field-"+k for k in shots]
        if clip:
            raise ValueError("Field uses stills only")
    else:
        with contextlib.redirect_stdout(io.StringIO()):
            events = Audit.audit(text)
            Audit.captures(root,True,True)
        allowed = ("parts mode gate upper_L h_m rad_s cell_J light_J pump_L_s saw_J residual_J "
                   "layout volts amps gen_W a_W b_W trip unloaded float hz line_V line_A branch_V "
                   "load_W kW_in idle_dc V A Nm Pa shaft_W heat_W")
        result["checkpoints"] = rows_from(events,set(allowed.split()))
        named = ("Preview Build 185 215 245 Lift Charge Lamp Pump Saw LowGear Single Patch Series "
                 "Harness Parallel Trip Free Running Float AC Wye Delta Impeller")
        names = ["Rig-"+k for k in named.split()]
        names += ["Sequence-"+str(k) for k in (200,230,260,510,944)]
        result["motion"] = dict(frame_ranges=[[20,1052,2],[1300,2450,2]],simulation_hz=60,frames=1093)
        if clip:
            result["motion"]["local_clip_sha256"] = digest(clip)
    media = {}
    for name in names:
        files = list(root.rglob(name+".png"))
        if len(files)!=1:
            raise ValueError("expected one capture at each checkpoint")
        media[name] = digest(files[0])
    result["local_png_sha256"] = media
    return result


if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile",type=Path)
    parser.add_argument("revision")
    parser.add_argument("adapter")
    parser.add_argument("module",type=Path)
    parser.add_argument("--clip",type=Path)
    args=parser.parse_args()
    print(json.dumps(index(args.profile,args.revision,args.adapter,args.module,args.clip),
                     indent=2,allow_nan=False))
