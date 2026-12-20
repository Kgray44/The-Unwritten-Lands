"""Standalone Development Editor. One checked start, then ordinary keys and sweeps."""
import argparse
from pathlib import Path
import re
import sys

import ReelWalk

root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root / "Tools"))
import Package
import UnrealLease


def route(low=False, third=False):
    menu = ReelWalk.book_route("menu", "Wildwood").split("831:Input.+key W,")[0].rstrip(",")
    # Hold through head flight, 0.32 s sleeve closure and loaded take-up of initial slack.
    events = {1120: "HookPierWoodStart", 1152: "+Six",
              1154: "-Six", 1160: "HookPierKeyAimDown", 1210: "HookPierKeyWindDown",
              1246: "HookPierKeyWindUp", 1256: "HookPierKeyAimUp",
              1266: "+S", 1276: "-S", 1286: "+Seven", 1288: "-Seven",
              1322: "+Six", 1324: "-Six"}
    if not third:
        events.update({1124: '+V', 1126: '-V'})
    for frame in (1164, 1176, 1186, 1196, 1202, 1206):
        events[frame] = "HookPierWoodLow" if low else "HookPierWoodAim"
    for frame in (1208, 1215, 1221, 1248, 1260, 1272, 1310):
        events[frame] = "Shot ShowUI"
    for frame in (1207, 1223, 1245, 1258, 1265, 1277, 1285, 1312, 1332):
        events[frame] = "HookPierWoodRead"

    def command(action):
        if action[0] in "+-":
            return f"Input.{action[0]}key {action[1:]}"
        return "Genesis.BookRoute " + action if action.startswith("Hook") else action

    return ",".join([menu, *(f"{i}:{command(a)}" for i, a in sorted(events.items()))])


def verify(text, low=False, third=False):
    assert "LogExit: Exiting" in text and "UPLANDS digest=845b1ddb " in text
    assert not re.search(r"REGION_REJECT|Ensure condition failed|Fatal error|: Error:|REEL_REFUSED|REEL_SITE |REEL_HANDOFF", text)
    commands = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
    assert ",".join(f"{t}:{cmd}" for cmd, t in commands) == route(low, third)
    assert re.search(r'TETHER_DRAW .*?first=' + str(int(not third)) + r'\b', text)
    for tag in ("WOOD_START ", "TETHER_DRAW ", "TETHER_STOW ", "cue=1 stage=2 "):
        assert text.count(tag) == 1, tag
    rows = [dict((k, float(v)) for k, v in re.findall(r"(\w+)=(-?[\d.]+)", s))
            for s in re.findall(r"WOOD_READ .*", text)]
    assert len(rows) == 9 and rows[0]["ground"] and rows[-1]["ground"]
    assert not rows[-1]["attached"] and rows[-1]["stage"] == -1
    if low:
        assert "WOOD_GRIP paid=" not in text and "REEL_START " not in text
        assert all(r["energy"] == rows[0]["energy"] and not r["attached"] for r in rows)
        assert "TETHER_FAILED_SHOT " in text
        print("Low strike refused without charge")
        return
    assert re.search(r"WOOD_FLOOR .*on=1 ok=1 .*groundNs=[1-9]", text)
    assert "WOOD_MATCH stem=876183355565 " in text
    assert text.count("WOOD_GRIP paid=54.000 ") == text.count("REEL_START ") == 1
    assert all(r["attached"] for r in rows[1:5])
    assert rows[0]["energy"] - rows[2]["energy"] > 54
    assert rows[2]["y"] < rows[0]["y"] - 5
    assert abs(rows[3]["paid"] - rows[4]["paid"]) < .005
    assert rows[5]["paid"] > rows[4]["paid"]
    assert "REEL_RECALL " in text and not rows[7]["attached"]
    print("Pull cm", rows[0]["y"] - rows[2]["y"], "spent J", rows[0]["energy"] - rows[-1]["energy"])


def run(key, mode):
    if not re.fullmatch(r"Grip[0-9]+[A-Za-z0-9]+", key):
        raise ValueError(key)
    log = Package.LOG / (key + ".log")
    folder = Package.ROOT / "Tests" / ("BookRoute-" + key)
    if log.exists() or folder.exists():
        raise FileExistsError(key)
    beam = mode in ("first", "third")
    script = ReelWalk.route(third=mode == "third", hold=True) if beam else route(mode == "low", mode == "woodthird")
    command = [Package.UE / "Engine/Binaries/Win64/UnrealEditor.exe", root / "UnwrittenLands.uproject",
               "/Game/UnwrittenLands/Worlds/Maps/L_Windward", "-game", "-unattended", "-RenderOffscreen",
               "-NoSplash", "-NoSound", "-FreeGaze", "-FieldCamera", "-WaymarkTest", "-BookRoute",
               "-CoveMenuReview", "-VerdantRoam", "-LivingWilds", "-TetherTrial", "-TetherReview", "-TetherRig",
               "-NoLiveCoding", "-NoP4", "-NoRestoreOpenAssets", "-NoAutoRecompile", "-Windowed",
               "-ForceRes", "-ResX=1600", "-ResY=900", "-NoIni", "-SaveToUserDir",
               "-UserDir=" + folder.as_posix(), "-abslog=" + log.as_posix(), "-Deterministic", "-fps=24",
               "-seconds=60", "-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES=1390", "-csvExecCmds=" + script]
    if not beam:
        command.append("-WoodGripReview")
    code = UnrealLease.run("core", key, 8 << 30, 6 << 30, list(map(str, command)))
    if code:
        raise SystemExit(code)
    text = log.read_text(errors="replace")
    assert len(list((folder/"Saved/Screenshots").rglob("ScreenShot*.png"))) == script.count(":Shot") + script.count(":Genesis.BookRoute Frame")
    if beam:
        ReelWalk.verify(text, third=mode == "third", hold=True)
    else:
        verify(text, mode == "low", mode == "woodthird")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key")
    parser.add_argument("mode", choices=("wood", "woodthird", "low", "first", "third"))
    args = parser.parse_args()
    run(args.key, args.mode)
