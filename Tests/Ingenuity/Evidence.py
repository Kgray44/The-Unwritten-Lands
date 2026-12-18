"""Print a compact public index of a closed private editor run. No paths, IDs or raw media."""
import argparse
import contextlib
import hashlib
import io
import json
import math
from pathlib import Path
import re
import subprocess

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


def verify_continuation(text, trace):
    names = ("Parallel","Trip","Free","Running","Float","AC","Wye","Delta","Impeller")
    lines = trace.splitlines()
    if len(lines)!=len(names):
        raise ValueError("incomplete external replay")
    result = {}
    for name,line in zip(names,lines):
        fields = line.split(",")
        if len(fields)!=9 or fields[0]!=name:
            raise ValueError("expected device replay row "+name)
        def sample(token):
            match = re.findall(r"INGENUITY "+token+r" (.+)",text)
            if len(match)!=1:
                raise ValueError(token)
            return {k:float(v) for k,v in re.findall(r"(\w+)=(\S+)",match[0])}
        row = sample(name)
        row["hz"] = sample("ac "+name)["hz"] if name in ("AC","Wye","Delta") else 0.
        row["motor_rad_s"] = sample("motor")["rad_s"] if name=="Impeller" else 0.
        keys = "gate upper_L rad_s cell_J light_J pump_L_s hz motor_rad_s".split()
        values = {k:float(v) for k,v in zip(keys,fields[1:])}
        for k,v in values.items():
            # Native logs use four decimal places, six for the advanced meters.
            limit = 0 if k=="gate" else 5.1e-7 if k in ("hz","motor_rad_s") else 5.1e-5
            if not math.isfinite(v) or not abs(v-row[k])<=limit:
                raise ValueError(f"readback mismatch at {name} {k}: {v} / {row[k]}")
        result[name]=values
    return result


def index(root, revision, overlay, module, clip, reader):
    if not re.fullmatch(r"IGE02-(Review|Field)-\d{8}-\d{6}",root.name):
        raise ValueError("unrecognized run")
    if not re.fullmatch(r"[a-f0-9]{40}",revision) or not re.fullmatch(r"[a-f0-9]{40}",overlay):
        raise ValueError("full tested revision and private adapter hashes required")
    log = root.with_suffix(".log")
    text = log.read_text(encoding="utf-8-sig",errors="replace")
    if root.name not in text:
        raise ValueError("log does not identify the requested private run")
    result = dict(run=root.name, engineering=revision, private_ui=overlay,
                  module_sha256=digest(module), log_sha256=digest(log))
    if root.name.startswith("IGE02-Field-"):
        shots = FieldAudit.audit(text,root)
        allowed = "upper_L rpm watts a_W b_W c_W battery_J wind_mps residual_J hz return_L_s motor_W"
        result["checkpoints"] = rows_from(shots,set(allowed.split()))
        names = ["Field-"+k for k in shots]
        if clip or reader:
            raise ValueError("Field uses stills only")
    else:
        with contextlib.redirect_stdout(io.StringIO()):
            events = Audit.audit(text)
            Audit.captures(root,True,True)
        if not reader:
            raise ValueError("supply a locally compiled Readback program for Entry")
        checkpoint=Audit.checkpoint(text,root)
        if Audit.dynamic(text):
            result["movement"] = Audit.movement(text)
        result["checkpoint_sha256"] = digest(checkpoint)
        result["reader_sha256"] = digest(reader)
        trace = subprocess.check_output([str(reader.resolve(strict=True)), str(checkpoint.resolve(strict=True))],
                                        text=True, stdin=subprocess.DEVNULL, timeout=15)
        if digest(checkpoint)!=result["checkpoint_sha256"]:
            raise ValueError("checkpoint changed during verification")
        result["external_replay"] = verify_continuation(text,trace)
        allowed = ("parts mode gate upper_L h_m rad_s cell_J light_J pump_L_s saw_J residual_J "
                   "layout volts amps gen_W a_W b_W trip unloaded float hz line_V line_A branch_V "
                   "load_W kW_in idle_dc V A Nm Pa shaft_W heat_W rotor_W")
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
    parser.add_argument("--reader",type=Path,help="trusted local Readback executable built from this revision")
    args=parser.parse_args()
    print(json.dumps(index(args.profile,args.revision,args.adapter,args.module,args.clip,args.reader),
                     indent=2,allow_nan=False))
