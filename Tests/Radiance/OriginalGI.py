"""Check the requested first-launch look against a real no-fill GPU reference.
This parity comparison is separate from HardwareWalk's dark-detail criterion.
"""
import argparse
import re
from pathlib import Path

from PIL import Image, ImageChops, ImageStat
from ReadShelter import SHOTS, capture, matched


def check(root, original, startup):
    ref, a, _, _ = capture(root, original)
    trial, b, _, _ = capture(root, startup)
    if not matched(ref, trial):
        raise ValueError("Different forest, camera or route")
    folders = []
    for name in [original, startup]:
        log = (root / "Evidence" / (name + ".log")).read_text(errors="replace")
        if name == startup:
            command, = re.findall(r"LogInit: Command Line: (.*)", log)
            if "-HighwoodOne" not in command or "-Rays=" in command or "-ShelterBounce" in command:
                raise ValueError("Expected Highwood startup without forced ray settings")
        for token in ("RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0 safe=0",
                      "LumenScreenProbeGatherHardwareRayTracing", "ReflectionHardwareRayTracingCS",
                      "HardwareRayTracing (inline)", "RayTracingScene", "LogExit: Exiting"):
            if token not in log:
                raise ValueError(token)
        pp = re.findall(r"WOOD_PP f=\d+ .*?leak=([.0-9]+) .*?hw=(\d)", log)
        if len(pp) < 50 or any(float(leak) != 0 or hw != "1" for leak, hw in pp):
            raise ValueError("Missing hardware or unexpected sky term")
        folders.append(root / ("Tests/BookRoute-" + name) / "Saved/Screenshots/WindowsEditor")
    errors = []
    for i, frame in enumerate(SHOTS):
        pair = [Image.open(folder / f"ScreenShot{i:05d}.png").convert("RGB") for folder in folders]
        delta = sum(ImageStat.Stat(ImageChops.difference(*pair)).mean) / 3
        errors.append(delta)
        print(frame, "mean RGB delta", round(delta, 3), "luma", a[i][3], b[i][3])
    if max(errors) > 3 or any(abs(x[3]-y[3]) > 4 for x, y in zip(a, b)):
        raise ValueError("Image difference warrants inspection")
    print("PASS", len(errors), "max frame mean RGB delta", max(errors))


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("root", type=Path)
    parser.add_argument("original")
    parser.add_argument("startup")
    args = parser.parse_args()
    check(args.root, args.original, args.startup)
