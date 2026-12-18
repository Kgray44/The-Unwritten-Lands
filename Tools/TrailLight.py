"""Matched Windward CapeProfile captures. Report bright ground pixels near landing."""
from pathlib import Path
import re
import sys

from PIL import Image
import numpy as np


def measure(log, folder):
    text = log.read_text(encoding="utf-8-sig", errors="replace")
    names = re.findall(r'Tracing Screenshot "(ScreenShot[0-9]+)" taken with size: 1628 x 1110', text)
    if ("-CapeProfile" not in text or "EMBODY_FILM PASS regular frames=312" not in text
            or len(names) != 312 or len(set(names)) != 312):
        raise ValueError("Need the full Windward 24 Hz CapeProfile at 1628 x 1110")
    for frame in (38, 74, 80, 83, 85, 87, 94, 234):
        with Image.open(folder / (names[frame]+".png")) as shot:
            if shot.size != (1628,1110):
                raise ValueError("Unexpected capture dimensions")
            pixels=np.asarray(shot.convert("RGB"),dtype=np.float32)
            luma=pixels @ np.array([.2126,.7152,.0722],dtype=np.float32)
            sample=luma[770:1110,655:1005]
            print(f"{log.stem} {frame:3} {names[frame]} ground median={np.median(sample):.1f} "
                  f"bright={np.count_nonzero(sample>=230)} frame median={np.median(luma):.1f}")


if __name__ == "__main__":
    root=Path(__file__).resolve().parents[1]
    for path in sys.argv[1:]:
        measure(Path(path),root / "Saved/Screenshots/WindowsEditor")
