"""Local-only synthetic workshop. The C++ recipe planner owns all results."""
import argparse
import json
import pathlib
import re
import subprocess
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

HTML=pathlib.Path(__file__).with_name("workshop.html")

def simulate(exe, params, revision):
    if set(params)-{"mode","twig","seed","operation"} or any(len(v)!=1 for v in params.values()):
        raise ValueError("Unknown or duplicate control")
    mode=params.get("mode",["manual"])[0]
    twig=params.get("twig",["142"])[0]
    seed=params.get("seed",["123"])[0]
    operation=params.get("operation",["consume"])[0]
    if operation not in ("consume","recover"):raise ValueError("Invalid operation")
    if mode not in ("manual","random") or not re.fullmatch(r"[0-9]{3}",twig) or not 100<=int(twig)<=199 or not re.fullmatch(r"[0-9]{1,10}",seed) or not 1<=int(seed)<=1000000000:
        raise ValueError("Invalid selection")
    result=subprocess.run([str(exe),mode,twig,seed,operation],capture_output=True,text=True,timeout=8,check=True)
    payload=json.loads(result.stdout)
    if len(payload["catalog"])!=110 or len(payload["timeline"])!=(6 if operation=="recover" else 5):
        raise ValueError("Unexpected solver result")
    payload["revision"]=revision
    return payload

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument("executable",type=pathlib.Path)
    ap.add_argument("--port",type=int,default=18770)
    ap.add_argument("--revision",required=True)
    a=ap.parse_args()
    if not re.fullmatch(r"[0-9a-f]{7,40}",a.revision):raise ValueError("Invalid revision")
    exe=a.executable.resolve(strict=True)
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):
            target=urlparse(self.path)
            if target.path=="/":
                data=HTML.read_bytes();kind="text/html; charset=utf-8";status=200
            elif target.path=="/craft":
                kind="application/json";status=200
                try:
                    if len(target.query)>512:raise ValueError("Query too long")
                    data=json.dumps(simulate(exe,parse_qs(target.query,keep_blank_values=True),a.revision),allow_nan=False).encode()
                except (ValueError,OSError,subprocess.SubprocessError):
                    status=400;data=b'{"error":"Selection unavailable, protected, reserved, or outside the lab limits."}'
            else:
                self.send_error(404);return
            self.send_response(status);self.send_header("Content-Type",kind);self.send_header("Cache-Control","no-store")
            self.send_header("Content-Length",str(len(data)));self.end_headers();self.wfile.write(data)
    httpd=ThreadingHTTPServer(("127.0.0.1",a.port),Handler)
    print(f"Artisan provenance workshop: http://127.0.0.1:{a.port}",flush=True)
    httpd.serve_forever()
if __name__=="__main__":main()
