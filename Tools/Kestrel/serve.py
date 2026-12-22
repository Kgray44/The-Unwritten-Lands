"""Local-only engineering laboratory. Standard library; no account or network service."""
import argparse
import json
import math
import pathlib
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
HTML = pathlib.Path(__file__).with_name("lab.html")

def simulate(executable, params):
    args = []
    for key, (lo, hi, default) in FIELDS.items():
        x = float(params.get(key, [default])[0])
        if not math.isfinite(x) or not lo <= x <= hi or (key == "rig" and x != int(x)):
            raise ValueError(f"Invalid {key}")
        args.append(str(x))
    r = subprocess.run([str(executable), *args], capture_output=True, text=True, timeout=15, check=True)
    result = json.loads(r.stdout)
    if len(result.get("trace", [])) > 6001:
        raise ValueError("Unexpected trace")
    return result

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("executable", type=pathlib.Path)
    ap.add_argument("--port", type=int, default=8765)
    args = ap.parse_args()
    executable = args.executable.resolve(strict=True)
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            target = urlparse(self.path)
            if target.path == "/":
                payload = HTML.read_bytes()
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
            elif target.path == "/simulate":
                try:
                    if len(target.query) > 2048:
                        raise ValueError("Query too long")
                    params = parse_qs(target.query)
                    if set(params) - set(FIELDS) or any(len(v) != 1 for v in params.values()):
                        raise ValueError("Invalid parameters")
                    payload = json.dumps(simulate(executable, params), allow_nan=False, separators=(",", ":")).encode()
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
