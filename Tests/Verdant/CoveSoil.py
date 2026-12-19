"""Check the same private passage with one dry-ground material change."""
from pathlib import Path
import sys
import re
from Cove import audit, ROUTES, snapshot
from CoveDetail import capture, summary


def evaluate(log, humus):
    path = log.parents[1] / "Tests" / ("BookRoute-" + log.stem)
    _, home, poses = audit(log, "menu", True, 109, humus)
    snapshot(path)
    data = log.read_text(errors="replace")
    visit = data.split("VALLEY_GENESIS recipe=8")[1]
    assert "COVE_HUMUS fallback" not in data
    assert "GENESIS_DISCHARGE rate_m3_s=0.38030 sections=630 " in visit
    opening = visit.split('CsvExecCommand : Shot" [Frame 1220]',1)[0]
    check = {}
    for marker, count in (("GENESIS_BASIN", 1), ("GENESIS_CHANNEL_ROCK", 1),
                          ("WILDS_SITE", 33), ("ARBOR V02 split=", 4)):
        lines = re.findall(re.escape(marker) + r"([^\r\n]+)", opening)
        assert len(lines) == count, (marker, len(lines))
        check[marker] = lines
    walk = opening.split("CsvExecCommand : Shot",1)[1]
    floor = re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)", walk)
    assert len(floor) == 400
    saved = path / "Saved"
    # A later restart in the same profile leaves a second capture.
    expected = {int(i) for i in re.findall(r"(\d+):Shot", ROUTES["menu"])}
    matches = []
    for csv in (saved / "Profiling/CSV").glob("*.csv"):
        with csv.open(encoding="utf-8-sig") as stream:
            header, frames, context = capture(stream)
        shots = {i for i,r in enumerate(frames, 1) if "CsvExecCommand : Shot" in r[0]}
        if shots == expected:
            matches.append((header, frames, context, shots))
    (header, frames, context, shots), = matches
    rows = [frames[i-1] for i in range(831,1098) if all(abs(i-j)>4 for j in shots)]
    assert len(rows) == 168
    for name in ("FrameTime","GPUTime"):
        print(log.stem, name, summary([float(r[header.index(name)]) for r in rows]))
    folder = saved / "Screenshots/WindowsEditor"
    for n in range(len(shots)+3):
        with (folder/f"ScreenShot{n:05}.png").open("rb") as f:
            assert f.read(24)[16:24] == bytes.fromhex("00000500000002d0")
    return home[3:], poses, check, floor, context


if __name__ == "__main__":
    if not __debug__ or len(sys.argv) != 3:
        raise SystemExit("Use CONTROL_LOG HUMUS_LOG with assertions enabled")
    a, b = map(Path, sys.argv[1:])
    assert evaluate(a, False) == evaluate(b, True)
    print("PASS matched terrain, river, feet, trees, wildlife, return position and capture settings")
