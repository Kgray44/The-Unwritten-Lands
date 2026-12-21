"""Encode only verified 24 Hz scene pairs. Never change or reuse a capture."""
import argparse
import json
from pathlib import Path
import re
import subprocess as sp
import sys
from ForestRead import journey

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
import Package


def encode(root,ffmpeg,metrics):
    # Bounded local evidence. Short sessions on the primary machine only.
    proof=journey(root,["MovieFixed","MovieAuto"])
    target=root/"Evidence"
    def reserve():
        sp.run(["powershell.exe","-NoProfile","-File",Package.GUARD,
                "-EstimatedCBytes",str(256<<20),"-EstimatedDBytes",str(3<<30)],check=True)
    def run(args):
        reserve()
        return sp.run([ffmpeg,"-hide_banner","-nostdin","-n","-loglevel","error","-stats",
                       "-threads","2",*args],stderr=sp.PIPE,check=True,timeout=270)
    def output(key):
        return target/("Highwood180"+key+".mp4")
    def verify(key):
        data=run(["-i",output(key),"-f","null","-"]).stderr
        assert int(re.findall(rb"frame=\s*(\d+)",data)[-1])==864 and b"time=00:00:36.00" in data
        print(key,output(key).stat().st_size,flush=True)
    params=["-color_range","tv","-colorspace","bt709","-color_primaries","bt709","-color_trc","bt709",
            "-c:v","libx264","-threads","3","-crf","14","-preset","veryfast","-pix_fmt","yuv420p",
            "-movflags","+faststart","-fs",str(920<<20)]
    if any(output(k).exists() for k in ["Fixed","Auto","Forest"]) or metrics.exists():
        raise FileExistsError("Use a fresh set of destination files")
    reserve()
    metrics.write_text(json.dumps(proof,allow_nan=False))
    for key in ["Fixed","Auto"]:
        folder=root/"Tests"/("BookRoute-Height179Movie"+key)/"Saved/Screenshots/WindowsEditor"
        run(["-framerate","24","-start_number","0","-i",folder/"ScreenShot%05d.png",
             "-vf","scale=out_color_matrix=bt709",*params,output(key)])
        verify(key)
    run(["-i",output("Fixed"),"-threads","2","-i",output("Auto"),"-filter_complex",
         "[0:v][1:v]hstack=inputs=2:shortest=1",*params,output("Forest")])
    verify("Forest")


if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("ffmpeg",type=Path)
    p.add_argument("metrics",type=Path)
    args=p.parse_args()
    encode(Package.ROOT,args.ffmpeg.resolve(),args.metrics)
