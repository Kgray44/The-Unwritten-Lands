"""Compare delivered 8-bit codes on V4's two archived lighting holds.

This does not recover scene radiance, identify motion or certify HDR.
Usage: python -B Tools/Radiance/ForestLight.py <archive root>
"""
import argparse
import hashlib
from pathlib import Path
import re

import numpy as np
from PIL import Image

# V4 ArchiveMetres.py d7db5063. Use the whole rectangle and both hold
# samples for code headroom, independently of V4's spatial sample grid.
HOLDS = {
    15: ("0 xyz=4771.75,14.00,874.47 direction=12.001,90.000 fov=90.000",
         {"rock": (60,225,258,312), "toe": (462,425,548,466), "spruce": (1149,214,1170,250)}),
    19: ("1 xyz=-26913.20,-18048.11,3530.00 direction=-53.791,23.025 fov=83.000",
         {"shadow": (30,304,124,377), "lit": (700,306,794,379), "needles": (914,426,1119,595)})
}
PROFILES = {"Noon": "9.0 cover=-0.35", "Cloud": "2.0 cover=0.29"}
EVENT = re.compile(r'(?:WOODLAND_LIGHT |REGION_EYE |Tracing Screenshot "|WILDWOOD_CANOPY |'
                   r'VERDANT_SURFACES |WILDWOOD_LITTER bound=).*')


def verify(log, profile, first):
    events = EVENT.findall(log)
    eye = "REGION_EYE digest=845b1ddb detached=" + HOLDS[first][0]
    if events.count(eye) != 1:
        raise ValueError("missing or ambiguous held optics")
    i = events.index(eye)
    required = ("WILDWOOD_CANOPY parents=1608 snapshot=f369b846551a948a ",
                "VERDANT_SURFACES rock=MI_Gneiss soil=MI_Mulch",
                "WILDWOOD_LITTER bound=1 ")
    for prefix in required:
        key = prefix.split()[0]
        rows = [row for row in events[:i] if row.startswith(key + " ")]
        if not rows or not rows[-1].startswith(prefix):
            raise ValueError("wrong forest binding " + key)
    light = "WOODLAND_LIGHT elevation=61.0 kelvin=6500 sun=" + PROFILES[profile] + " air=1.000 rain=0.000"
    shots = [f'Tracing Screenshot "ScreenShot{n:05d}" taken with size: 1280 x 720' for n in (first, first+1)]
    if events[i-1:i+3] != [light, eye, *shots] or any(events.count(row) != 1 for row in shots):
        raise ValueError("unmatched lighting or screenshot pair")


def codes(a, b):
    if a.shape != b.shape or a.ndim != 3 or a.shape[-1] != 3 or not a.size:
        raise ValueError("unmatched RGB")
    if a.dtype != np.uint8 or b.dtype != np.uint8:
        raise ValueError("expected byte codes")
    y = np.stack([a,b]) @ [.2126,.7152,.0722]
    peak = np.maximum(a.max(axis=2), b.max(axis=2))
    white = np.minimum(a.min(axis=2), b.min(axis=2)) == 255
    return (peak.size, int((peak == 255).sum()), int(white.sum()), int((peak >= 250).sum()),
            *np.percentile(y, [1,50,99]), np.percentile(abs(y[0]-y[1]),95))


def read(path):
    with Image.open(path) as img:
        if img.size != (1280,720) or img.mode not in ("RGB","RGBA") or img.format != "PNG":
            raise ValueError("wrong archive format")
        rgb = np.asarray(img.convert("RGB"))
    print(path.stem, hashlib.sha256(rgb.tobytes()).hexdigest()[:16])
    return rgb


def compare(root):
    results = []
    for profile in PROFILES:
        run = "118-WildwoodWalkSun" + profile
        log = (root/"Evidence"/(run+".log")).read_text(errors="replace")
        folder = root/"Tests"/("BookRoute-"+run)/"Saved/Screenshots/WindowsEditor"
        print(profile)
        for first, (_, boxes) in HOLDS.items():
            verify(log, profile, first)
            pair = [read(folder/f"ScreenShot{n:05d}.png") for n in (first,first+1)]
            for name, (x,y,r,b) in boxes.items():
                results.append((profile, name, *codes(*(im[y:b,x:r] for im in pair))))
    print("profile patch sites any255 bothWhite any250 Y01 Y50 Y99 absHoldDelta95")
    for row in results:
        print(*row[:6], *(f"{v:.2f}" for v in row[6:]))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    compare(parser.parse_args().root)
