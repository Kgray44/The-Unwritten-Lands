"""Local-only engineering laboratory. Standard library; no account or network service."""
import argparse
import json
import math
import pathlib
import re
import subprocess
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

FIELDS = {
    "rig": (0, 2, 0), "height": (0, 1000, 100), "speed": (0, 50, 8),
    "vertical": (-30, 20, 0), "delay": (0, 60, 0), "bank": (-1, 1, 0),
    "pitch": (-1, 1, 0), "windx": (-30, 30, 0), "windy": (-30, 30, 0),
    "mass": (0, 300, 0), "area": (0, 35, 0), "span": (0, 20, 0), "thermal": (0, 8, 0),
    "efficiency": (0, 1, 0), "opening": (0, 5, 0), "liftScale": (.5, 1.5, 1), "dragScale": (.5, 2, 1)
}
LEGACY_FIELDS = tuple(FIELDS)
FIELDS.update({"maneuverStart": (0, 600, 0), "maneuverDuration": (0, 120, 0), "maneuverBank": (-1, 1, 0),
               "maneuverPitch": (-1, 1, 0), "recoveryDuration": (0, 120, 0), "recoveryPitch": (-1, 1, -.5),
               "flareHeight": (0, 30, 0), "flarePitch": (-1, 1, .5)})
V2_FIELDS = tuple(FIELDS)
FIELDS.update({"density": (.3, 1.6, 1.2), "ridgeX": (-2, 2, 0), "ridgeY": (-2, 2, 0), "exposure": (0, 1, 1)})
V3_FIELDS = tuple(FIELDS)
FIELDS.update({"leftCondition": (0,1,1), "rightCondition": (0,1,1), "clothCondition": (0,1,1),
               "hingeCondition": (0,1,1), "braceCondition": (0,1,1), "harnessCondition": (0,1,1)})
V4_FIELDS = tuple(FIELDS)
FIELDS.update({"atmosphereMode":(0,1,0),"thermalX":(-500,500,150),"thermalY":(-500,500,0),
               "thermalRadius":(5,300,80),"thermalHeight":(20,1500,300),"thermalLife":(10,3600,600),
               "thermalAge":(0,3600,0),"thermalDrift":(0,1,1),"heating":(0,1,1),"canopyShade":(0,1,0),
               "canopyHeight":(1,100,18),"gust":(0,1,0),"cloud":(0,1,0),"wetness":(0,1,0),"sun":(-18,90,90),"airSeed":(0,1000000,31)})
V5_FIELDS = tuple(FIELDS)
FIELDS.update({"sourceShade":(0,1,0),"sourceRain":(0,1,0),"solarYaw":(-180,180,0),"sourceAspect":(0,1,0)})
V6_FIELDS = tuple(FIELDS)
FIELDS.update({"practiceEnvelope":(0,1,0),"holdAfterManeuver":(0,1,0)})
HTML = pathlib.Path(__file__).with_name("lab.html")

def normalize(params):
    if set(params) - set(FIELDS):
        raise ValueError("Unknown input")
    normalized = {}
    for key, (lo, hi, default) in FIELDS.items():
        x = float(params.get(key, [default])[0])
        if not math.isfinite(x) or not lo <= x <= hi or (key in ("rig","atmosphereMode","airSeed","sourceAspect","practiceEnvelope","holdAfterManeuver") and x != int(x)):
            raise ValueError(f"Invalid {key}")
        normalized[key] = x
    # v1–v5 used uniform shade for the source and observer.
    if "sourceShade" not in params:normalized["sourceShade"]=normalized["canopyShade"]
    return normalized

def setup_record(run):
    return {"schema": "kestrel-flight-setup/v7", "solverRevision": run["solverRevision"],
            "inputs": run["inputs"], "timeCapSeconds": run["timeCapSeconds"], "substepHz": run["substepHz"]}

def setup_query(setup):
    if not isinstance(setup, dict) or setup.get("schema") not in ("kestrel-flight-setup/v1", "kestrel-flight-setup/v2", "kestrel-flight-setup/v3", "kestrel-flight-setup/v4", "kestrel-flight-setup/v5", "kestrel-flight-setup/v6", "kestrel-flight-setup/v7") or not isinstance(setup.get("inputs"), dict):
        raise ValueError("Invalid setup")
    inputs = setup["inputs"]
    expected = LEGACY_FIELDS if setup["schema"].endswith("/v1") else V2_FIELDS if setup["schema"].endswith("/v2") else V3_FIELDS if setup["schema"].endswith("/v3") else V4_FIELDS if setup["schema"].endswith("/v4") else V5_FIELDS if setup["schema"].endswith("/v5") else V6_FIELDS if setup["schema"].endswith("/v6") else FIELDS
    if set(inputs) != set(expected) or any(type(v) not in (int, float) for v in inputs.values()):
        raise ValueError("Invalid setup values")
    normalized = normalize({k:[v] for k,v in inputs.items()})
    return {k:[str(v)] for k,v in normalized.items()}

def simulate(executable, params, revision="unrecorded-local-build"):
    if revision!="unrecorded-local-build" and not re.fullmatch(r"[0-9a-f]{7,40}",revision):
        raise ValueError("Invalid source revision")
    inputs=normalize(params)
    args=[str(inputs[k]) for k in FIELDS]
    r = subprocess.run([str(executable), *args], capture_output=True, text=True, timeout=15, check=True)
    result = json.loads(r.stdout)
    if len(result.get("trace", [])) > 6001:
        raise ValueError("Unexpected trace")
    result.update(solverRevision=revision,inputs=inputs,timeCapSeconds=600,substepHz=120)
    return result

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("executable", type=pathlib.Path)
    ap.add_argument("--port", type=int, default=8765)
    ap.add_argument("--revision", default="unrecorded-local-build", help="Exact source SHA used for the compiled executable")
    args = ap.parse_args()
    executable = args.executable.resolve(strict=True)
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            target = urlparse(self.path)
            if target.path == "/":
                payload = HTML.read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
            elif target.path == "/capabilities":
                payload=b'{"version":7,"schema":"kestrel-flight-setup/v7"}'
                self.send_response(200);self.send_header("Content-Type", "application/json")
            elif target.path == "/simulate":
                try:
                    if len(target.query) > 2048:
                        raise ValueError("Query too long")
                    params = parse_qs(target.query)
                    if set(params) - set(FIELDS) or any(len(v) != 1 for v in params.values()):
                        raise ValueError("Invalid parameters")
                    payload = json.dumps(simulate(executable, params, args.revision), allow_nan=False, separators=(",", ":")).encode()
                    self.send_response(200)
                except (ValueError, OSError, subprocess.SubprocessError):
                    payload = b'{"error":"Parameters outside supported simulation envelope"}'
                    self.send_response(400)
                self.send_header("Content-Type", "application/json")
            else:
                self.send_error(404)
                return
            self.send_header("Cache-Control", "no-store")
            self.send_header("Content-Length", str(len(payload)))
            self.end_headers()
            self.wfile.write(payload)
    httpd = ThreadingHTTPServer(("127.0.0.1", args.port), Handler)
    print(f"Kestrel Flight Lab: http://127.0.0.1:{args.port}", flush=True)
    httpd.serve_forever()

if __name__ == "__main__":
    main()
