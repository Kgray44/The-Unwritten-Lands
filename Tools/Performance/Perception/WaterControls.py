"""Read the five closed 083 ford controls. No image access or timing claims.

Run python -B -m Tools.Performance.Perception.WaterControls <evidence-directory>.
"""
import argparse
from pathlib import Path
import re

from . import ColumnLog as C, ColumnReplay
from .FordReturn import LIMIT, require

# First screenshot, five observed settlement frames, console overrides,
# final reflection setting. These are archive identities, not user presets.
ROUTES = {
    "Native": (5611, (99, 147, 345, 663, 783), (), 1),
    "SoftShadow": (5597, (105, 153, 339, 663, 783), ("VSMFiltering 1",), 1),
    "Filter": (5569, (111, 147, 339, 663, 783),
               ("Reflection.Denoising 1", "Reflection.ScreenSpaceReconstruction 1"), 1),
    "Sky": (5583, (93, 153, 345, 663, 783), ("Reflection 2",), 2),
    "NoReflection": (5555, (105, 147, 345, 663, 783), ("Reflection 0",), 0),
}
ARMS = tuple(ROUTES)
BASE = "r.Water.SingleLayer."
FRAME_ZERO = re.compile(r"^\[[\d.:-]+\]\[ *0\]")


def settings(text, arm):
    _, _, overrides, reflection = ROUTES[arm]
    command = C.NATIVE.replace("ToggleImmersive", "ToggleImmersive"+"".join(","+BASE+x for x in overrides))
    if arm == "SoftShadow":
        override = "-ini:Engine:[SystemSettings]:"+BASE+C.WATER[0]+"=1 "
        command = command.replace("-FleckProjection", override+"-FleckProjection")
    require(C._dry_command(text) == command, "water command")
    raw, = re.findall(r"^LogInit: Command Line: (.*)$", text, re.M)
    metadata, = re.findall(r"^LogCsvProfiler: Display: Metadata set : commandline=.*$", text, re.M)
    require(metadata.endswith('.uproject" '+raw+'""') and metadata.count(BASE) == raw.count(BASE),
            "water command metadata")
    shadows = arm in ("Native", "SoftShadow")
    expected = []
    if shadows:
        expected.append("LogConfig: Set CVar [["+BASE+C.WATER[0]+":1]]")
    if arm == "Native":
        expected.append("LogConfig: Set CVar [["+BASE+C.WATER[1]+":1]]")
    for override in overrides:
        key, value = override.split()
        expected.extend(["Cmd: "+BASE+override, f'{BASE}{key} = "{value}"'])
    sources = ("SystemSettingsIni" if shadows else "Constructor",
               "Scalability" if arm == "Native" else "Console" if shadows else "Constructor",
               "Console" if reflection != 1 else "Constructor")
    for key, value, source in zip(C.WATER, (int(shadows), int(shadows), reflection), sources, strict=True):
        expected.extend(["Cmd: "+BASE+key, f'{BASE}{key} = "{value}" LastSetBy: {source}'])
    observed = []
    for line in text.splitlines():
        if "LogPlayLevel: Creating play world package:" in line:
            require(observed == expected, "water settings before PIE")
        if BASE.lower() not in line.lower() or line in (metadata, "LogInit: Command Line: "+raw):
            continue
        body, matched = FRAME_ZERO.subn("", line)
        require(matched or body.startswith("LogConfig: Set CVar [["), "water setting frame")
        observed.append(" ".join(body.split()))
        require(len(observed) <= len(expected), "extra water setting")
    require(observed == expected, "water settings")


def parse(text, arm):
    require(arm in ROUTES and len(text) <= LIMIT, "water arm or size")
    text = text.replace("\r\n", "\n")
    settings(text, arm)
    start, frames, _, _ = ROUTES[arm]
    # In SoftShadow two updates have the next update's log prefix.
    # Preserve both 60 Hz records at their own measured simulation times.
    delayed = {2389: 391, 2400: 402} if arm == "SoftShadow" else {}
    groups, numbers = C._records(*C._world(text), frames, delayed)
    ColumnReplay.reconstruct(groups)
    names = [f"ScreenShot{i:05d}" for i in range(start, start+14)]
    require(numbers == list(range(start, start+14)) and
            re.findall(r'Tracing Screenshot "([^"\r\n]*)"', text) == names, "water shots")
    views = [v for g in groups for v in g["views"]]
    return list(zip(names, views, strict=True))


def read(log_path: Path, arm: str):
    with log_path.open("rb") as stream:
        data = stream.read(LIMIT+1)
    require(len(data) <= LIMIT, "water log size")
    return parse(data.decode("utf-8-sig"), arm)


def read_all(paths):
    require(set(paths) == set(ARMS), "five water controls")
    runs = {arm: read(paths[arm], arm) for arm in ARMS}
    reference = [v for _, v in runs["Native"]]
    require(all([v for _, v in shots] == reference for shots in runs.values())
            and len({name for shots in runs.values() for name, _ in shots}) == 70, "unmatched water captures")
    return runs


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path)
    args = parser.parse_args()
    try:
        read_all({arm: args.directory/f"083-{arm}.log" for arm in ARMS})
    except (OSError, ValueError):
        parser.error("Expected the five complete matched 083 water controls")
    print("PASS 5 water controls, 14 matched shot-time calibrations, 70 distinct log receipts. No images checked.")
