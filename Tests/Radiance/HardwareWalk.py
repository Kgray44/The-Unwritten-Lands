"""Compare a closed native GPU profile to the identical SDR Highwood walk."""
from pathlib import Path
import argparse
import csv
import math
import re
from statistics import median, mean, quantiles
from ReadShelter import capture, matched


def audit(root, ref, name):
    route, data, frames, _ = capture(root, name)
    if not matched(ref, route):
        raise ValueError("Movement, tree or optical mismatch")
    log = (root/"Evidence"/(name+".log")).read_text(encoding="utf-8",errors="replace")
    state, = re.findall(r"RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=(\d) lumen=(\d) lighting=(\d) fog=(\d) safe=0", log)
    sun, lumen, hit, fog = map(int, state)
    passes = {}
    for line in log.splitlines():
        if "LogRHI: Display:" not in line or " ms " not in line:
            continue
        cols = line.split("\u2503")
        if len(cols) < 5:
            continue
        times = re.findall(r"([\d.]+) ms", line)
        if times:
            passes[cols[-2].strip()] = float(times[-1])
    for label, expected in (("RayTracedShadow (spp=", sun), ("RayTracedShadowedDirectionalLight", fog),
                            ("LumenScreenProbeGatherHardwareRayTracing", lumen),
                            ("ReflectionHardwareRayTracing", lumen)):
        if any(event.startswith(label) for event in passes) != bool(expected):
            raise ValueError(f"Unexpected GPU path for {label}")
    if "RayTracingScene" not in passes or passes["RayTracingScene"] <= 0:
        raise ValueError("Missing trace scene")
    print(name, "sun, lumen, hit setting, fog", state)
    for k, v in passes.items():
        if k.startswith(("RayTracedShadow", "ReflectionHardwareRayTracing", "HardwareRayTracing (inline)", "RayTracingScene")):
            print(k, v, "ms at profile capture only")
    print("Shade at rest", data[8], "clearing", data[17], "evening", data[24])
    file, = (root/f"Tests/BookRoute-{name}/Saved/Profiling/CSV").glob("*.csv")
    with file.open(encoding="utf-8-sig") as stream:
        rows = list(csv.DictReader(stream))[:-2]
    start = next(i for i,r in enumerate(rows) if "Input.+key W" in r["EVENTS"]) - 951
    events = [i for i,r in enumerate(rows) if "Shot" in r["EVENTS"] or "Input." in r["EVENTS"]]
    runs = [r for i,r in enumerate(rows) if all(abs(j-i)>3 for j in events)
            and (957<=i-start<1080 or 1592<=i-start<1715 or 2382<=i-start<2505)]
    if len(runs) < 250:
        raise ValueError("Short movement sample")
    times = [float(r["FrameTime"]) for r in runs]
    slow = sorted(times, reverse=True)[:math.ceil(len(times)/100)]
    q = quantiles(times, n=100)
    print("moving n p50 p95 p99 low FPS",len(times),median(times),q[94],q[98],1000/mean(slow))
    for key in ("GPUTime", "GameThreadTime", "RenderThreadTime", "GPUMem/LocalUsedMB",
                "RHI/DrawCalls", "RayTracingGeometry/TotalResidentSizeMB", "GPU/RayTracingScene"):
        values = [float(r[key]) for r in runs]
        print(key, "median",median(values),"max",max(values))
    if any(d[5] > 1 for d in (data[8], data[10], data[24])):
        raise ValueError("Excessive near-black pixels in shelter")


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("root",type=Path)
    cli.add_argument("control")
    cli.add_argument("test")
    args = cli.parse_args()
    audit(args.root, capture(args.root, args.control)[0], args.test)
