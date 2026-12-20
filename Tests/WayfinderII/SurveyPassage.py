"""Print the private 24 Hz BookRoute events or verify a completed 1280x720 run.

Use a fresh solo Development Editor profile with -ProvincePassage and the
usual protected offscreen BookRoute flags, 2030 frames. Compare against
a previously inspected World148B map of the same seed at screenshot 10.
The second query after Back must fail. No pawn travel is exercised.
"""
import argparse
from pathlib import Path
import re


def route():
    commands = "197:Frame,205:Down,211:Down,217:Down,223:Down,229:Down,235:Down,249:Frame,265:Enter,282:Frame,700:Frame,980:Frame,1001:Down,1006:Down,1011:Down,1020:Frame,1030:Enter,1040:Frame,1045:Right,1051:Right,1057:Right,1063:Right,1075:Enter,1082:Right,1088:Enter,1095:Left,1102:Enter,1108:Up,1114:Frame,1120:Enter,1132:Frame,1640:Frame,1950:Frame,1956:ProvinceCheck,1960:Escape,1974:ProvinceCheck,1980:Frame"
    return ",".join(item.replace(":", ":Genesis.BookRoute ") for item in commands.split(","))


def check(text):
    expected = [item.split(" ")[-1] for item in route().split(",")
                if not item.endswith((" Frame", " ProvinceCheck"))]
    observed = re.findall(r"GENESIS_BOOK key=(\w+) handled=(\d)", text)
    if observed != [(key, "1") for key in expected]:
        raise ValueError("menu route did not match")
    if re.findall(r"PROVINCE_CHECK accepted=(\d)", text) != ["1", "0"]:
        raise ValueError("missing contact or stale draft")
    rows = re.findall(r"PROVINCE_CONTACT terrain=(\w+) sections=(\d+) steps=(\d+) grade=([\d.]+) error_cm=([\d.]+)", text)
    if len(rows) != 1 or rows[0][:3] != ("99a651677a7bd471", "15", "292"):
        raise ValueError("different terrain or incomplete sweep")
    if not (0 < float(rows[0][3]) <= .35 and 0 <= float(rows[0][4]) <= .05):
        raise ValueError("contact out of bounds")
    if not text.index("PROVINCE_CONTACT") < text.index("PROVINCE_CHECK accepted=1") < text.index("GENESIS_BOOK key=Escape") < text.index("PROVINCE_CHECK accepted=0"):
        raise ValueError("wrong order")
    return rows[0]


def compare(folder, reference):
    from PIL import Image
    def pixels(file):
        with Image.open(file) as image:
            if image.size != (1280, 720):
                raise ValueError("different viewport")
            region = image.convert("RGB").crop((140, 78, 600, 541))
            return list(region.get_flattened_data() if hasattr(region, "get_flattened_data") else region.getdata())
    fixed = pixels(folder / "ScreenShot00010.png")
    if fixed != pixels(reference) or len(set(fixed)) < 1000:
        raise ValueError("manual survey changed or absent")
    changed = sum(a != b for a, b in zip(fixed, pixels(folder / "ScreenShot00003.png")))
    if changed < len(fixed) // 2:
        raise ValueError("random survey was not distinct, inspect manually")
    return changed


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", nargs=3, type=Path, metavar=("LOG", "SCREENSHOTS", "REFERENCE"))
    args = parser.parse_args()
    if args.check:
        log, frames, reference = args.check
        print(check(log.read_text(encoding="utf-8", errors="replace")), compare(frames, reference))
    else:
        print(route())
