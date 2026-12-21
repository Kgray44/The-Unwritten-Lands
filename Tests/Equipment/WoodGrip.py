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


def route(low=False, third=False, seam=False, coast=False):
    menu = ReelWalk.book_route("menu", "Wildwood").split("831:Input.+key W,")[0].rstrip(",")
    # Hold through head flight, 0.32 s sleeve closure and loaded take-up of initial slack.
    events = {1120: "HookPierWoodStart", 1152: "+Six",
              1154: "-Six", 1160: "HookPierKeyAimDown", 1210: "HookPierKeyWindDown",
              1246: "HookPierKeyWindUp", 1247: "HookPierKeyAimUp",
              1251: "+S", 1255: "-S", 1257: "+Seven", 1259: "-Seven",
              1322: "+Six", 1324: "-Six"}
    if not third:
        events.update({1124: '+V', 1126: '-V'})
    for frame in (1164, 1176, 1186, 1196, 1202, 1206):
        events[frame] = "HookPierWoodLow" if low else "HookPierWoodAim"
    for frame in (1208, 1215, 1221, 1253, 1272, 1310):
        events[frame] = "Shot ShowUI"
    for frame in (1207, 1223, 1245, 1248, 1250, 1254, 1256, 1312, 1332):
        events[frame] = "HookPierWoodRead"

    if not low and not seam:
        # Include the opening and initial retreat, before the final dock.
        for frame in (1258, 1260, 1261, 1262):
            events[frame] = "Shot ShowUI"
    if seam:
        # Stay on the wind control past the first terrain edge. Never insert
        # a blocker or alter the floor. Require the actual refusal and release.
        events = {t: cmd for t, cmd in events.items() if t < 1246}
        events.update({1253: "Shot ShowUI", 1265: "HookPierWoodRead",
                       1270: "HookPierKeyWindUp", 1272: "HookPierKeyAimUp",
                       1280: "HookPierWoodRead", 1290: "Shot ShowUI",
                       1300: "HookPierWoodRead", 1310: "+Six", 1312: "-Six",
                       1332: "HookPierWoodRead"})

    # The original long coast crosses a measured change in slope one tick
    # before recall. Keep that refusal as its own case. Test manual release
    # on the first face with one less tick of winding and the same brake,
    # payout and recall intervals. No capsule or contact override.
    if not (seam or low or coast):
        events = {t-1 if t>=1245 else t: cmd for t,cmd in events.items()}

    def command(action):
        if action[0] in "+-":
            return f"Input.{action[0]}key {action[1:]}"
        return "Genesis.BookRoute " + action if action.startswith("Hook") else action

    return ",".join([menu, *(f"{i}:{command(a)}" for i, a in sorted(events.items()))])


def verify(text, low=False, third=False, seam=False, coast=False, *, joined_move=False):
    assert "LogExit: Exiting" in text and "UPLANDS digest=845b1ddb " in text
    assert not re.search(r"REGION_REJECT|Ensure condition failed|Fatal error|: Error:|REEL_REFUSED|REEL_SITE |REEL_HANDOFF", text)
    commands = re.findall(r'CsvExecCommand : ([^"]+)" \[Frame (\d+)\]', text)
    assert ",".join(f"{t}:{cmd}" for cmd, t in commands) == route(low, third, seam, coast)
    assert re.search(r'TETHER_DRAW .*?first=' + str(int(not third)) + r'\b', text)
    # A close impact can resolve in the firing tick, superseding the Fired cue.
    hits = re.findall(r"WOOD_HIT stem=876183355565 item=(\d+) form=202 height=([\d.]+)", text)
    assert len(hits) == 1 and text.count("WOOD_HIT ") == 1
    item, height = hits[0]
    assert (75 < float(height) < 125) if low else (190 < float(height) < 245)
    for tag in ("WOOD_START ", "TETHER_DRAW ", "TETHER_STOW "):
        assert text.count(tag) == 1, tag
    rows = [dict((k, float(v)) for k, v in re.findall(r"(\w+)=(-?[\d.]+)", s))
            for s in re.findall(r"WOOD_READ .*", text)]
    assert len(rows) == (7 if seam else 9) and rows[0]["ground"] and rows[-1]["ground"]
    assert not rows[-1]["attached"] and rows[-1]["stage"] == -1
    if low:
        assert "WOOD_GRIP paid=" not in text and "REEL_START " not in text
        assert all(r["energy"] == rows[0]["energy"] and not r["attached"] for r in rows)
        assert "TETHER_FAILED_SHOT " in text
        print("Low strike refused without charge")
        return
    assert re.search(r"WOOD_FLOOR .*on=1 ok=1 .*groundNs=[1-9]", text)
    assert f"WOOD_MATCH stem=876183355565 item={item} " in text
    assert text.count("WOOD_GRIP paid=54.000 ") == text.count("REEL_START ") == 1
    if coast and not joined_move:
        assert all(r["attached"] for r in rows[1:7])
        assert rows[6]["y"] < rows[0]["y"] - 45
        assert rows[5]["paid"] > rows[4]["paid"]
        assert re.search(r"WOOD_FLOOR step=\d+ rest=0 on=1 ok=0 ", text)
        assert text.count("WOOD_ROLLBACK ") == 1 and rows[-2]["ground"]
        assert not rows[-2]["attached"] and rows[-1]["energy"] == rows[6]["energy"]
        return
    if seam:
        assert rows[1]["attached"] and min(r["y"] for r in rows) < rows[0]["y"] - 5
        failed, = re.findall(r"WOOD_FLOOR step=(\d+) rest=0 on=1 ok=0 ", text)
        accepted, reserve = re.findall(r"WOOD_ROLLBACK step=(\d+) reserve=([\d.]+)", text)[0]
        assert int(failed) == int(accepted) + 1 and text.count("WOOD_ROLLBACK ") == 1
        assert all(not r["attached"] and r["energy"] == float(reserve) for r in rows[-3:])
        assert rows[-2]["ground"] and "REEL_HANDOFF" not in text
        print("Returned to native movement at a rejected floor change", failed)
        return
    assert "WOOD_ROLLBACK " not in text
    assert all(r["attached"] for r in rows[1:5])
    assert rows[0]["energy"] - rows[2]["energy"] > 54
    assert rows[2]["y"] < rows[0]["y"] - 5
    assert abs(rows[3]["paid"] - rows[4]["paid"]) < .005
    assert rows[5]["paid"] > rows[4]["paid"] and rows[6]["attached"]
    assert "REEL_RECALL " in text and not rows[7]["attached"]
    print("Pull cm", rows[0]["y"] - rows[2]["y"], "spent J", rows[0]["energy"] - rows[-1]["energy"])


def sight(text, low=False):
    # Only the HUD asks for a sight reading. Require the last actual reading
    # after aim settles, before the first launch, with no grip yet acquired.
    begin = text.index('CsvExecCommand : Genesis.BookRoute HookPierWoodRead" [Frame 1207]')
    end = text.index('CsvExecCommand : Genesis.BookRoute HookPierKeyWindDown" [Frame 1210]')
    sample = text[begin:end]
    assert "WOOD_GRIP " not in sample and "WOOD_HIT " not in sample
    cues = re.findall(r"WOOD_SIGHT cue=(\d+) strike=([\d.]+) low=([\d.]+) high=([\d.]+)", sample)
    assert cues, "no sight at the pre-shot mark"
    cue, strike, bottom, top = map(float, cues[-1])
    assert 0 < bottom < top and strike > 0
    assert (cue == 5 and strike < bottom) if low else (cue == 7 and bottom <= strike <= top)
    hit = float(re.search(r"WOOD_HIT [^\n]*?height=([\d.]+)", text[end:])[1])
    assert abs(strike-hit) < 1., (strike,hit)


def joined(text):
    assert "-WoodKeepCreaseStop" not in text
    assert text.count("WOOD_JOIN ") == 1 and "WOOD_ROLLBACK " not in text
    join = re.search(r"WOOD_JOIN step=(\d+) split=([\d.]+) firstCm=([\d.]+) "
                     r"secondCm=([\d.]+) lossJ=([\d.]+) debitJ=([\d.]+)", text)
    assert join
    step, split, first, second, heat, cost = map(float, join.groups())
    assert step == 197 and 0 < split < 1/120 and min(first, second, heat) > 0 and cost == 0
    # Same transaction first rejected a one-plane move, then swept both
    # legs and committed once. Manual recall follows that accepted movement.
    before = text[:join.start()]
    assert re.findall(r"WOOD_FLOOR step=197 rest=0 on=1 ok=(\d)", before) == ["0", "1"]
    after = text[join.end():]
    assert "WOOD_FLOOR step=198 rest=0 on=1 ok=1" in after
    assert after.index('CsvExecCommand : Input.+key Seven"') < after.index("REEL_RECALL ")


def run(key, mode):
    if not re.fullmatch(r"Grip[0-9]+[A-Za-z0-9]+", key):
        raise ValueError(key)
    log = Package.LOG / (key + ".log")
    folder = Package.ROOT / "Tests" / ("BookRoute-" + key)
    if log.exists() or folder.exists():
        raise FileExistsError(key)
    beam = mode in ("first", "third")
    options = (mode == "low", mode.endswith("third"), mode.startswith("seam"), mode in ("coast", "join"))
    script = ReelWalk.route(third=mode == "third", hold=True) if beam else route(*options)
    command = [Package.UE / "Engine/Binaries/Win64/UnrealEditor.exe", root / "UnwrittenLands.uproject",
               "/Game/UnwrittenLands/Worlds/Maps/L_Windward", "-game", "-unattended", "-RenderOffscreen",
               "-NoSplash", "-NoSound", "-FreeGaze", "-FieldCamera", "-WaymarkTest", "-BookRoute",
               "-CoveMenuReview", "-VerdantRoam", "-LivingWilds", "-TetherTrial", "-TetherReview", "-TetherRig",
               "-NoLiveCoding", "-NoP4", "-NoRestoreOpenAssets", "-NoAutoRecompile", "-Windowed",
               "-ForceRes", "-ResX=1600", "-ResY=900", "-NoIni", "-SaveToUserDir",
               "-UserDir=" + folder.as_posix(), "-abslog=" + log.as_posix(), "-Deterministic", "-fps=24",
               "-seconds=60", "-ExecCmds=DisableAllScreenMessages,CsvProfile FRAMES=1390", "-csvExecCmds=" + script]
    if not beam:
        command.extend(["-WoodGripReview", "-TetherNaturalReview"])
    if mode == "coast":
        command.append("-WoodKeepCreaseStop")
    code = UnrealLease.run("core", key, 8 << 30, 6 << 30, list(map(str, command)))
    if code:
        raise SystemExit(code)
    text = log.read_text(errors="replace")
    assert len(list((folder/"Saved/Screenshots").rglob("ScreenShot*.png"))) == script.count(":Shot") + script.count(":Genesis.BookRoute Frame")
    if beam:
        ReelWalk.verify(text, third=mode == "third", hold=True)
    else:
        verify(text, *options, joined_move=mode == "join")
        sight(text, low=mode == "low")
        if mode == "join":
            joined(text)
        if mode == "coast":
            assert "-WoodKeepCreaseStop" in text and "WOOD_JOIN " not in text


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("key")
    parser.add_argument("mode", choices=("wood", "woodthird", "coast", "join", "seam", "seamthird", "low", "first", "third"))
    args = parser.parse_args()
    run(args.key, args.mode)
