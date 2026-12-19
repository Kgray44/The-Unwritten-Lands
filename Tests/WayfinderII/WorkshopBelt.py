"""Insert belt edits on the real wired starter. Use the same launch flags as Workshop.py."""
from pathlib import Path
import re
import runpy
import sys

ordinary = runpy.run_path(str(Path(__file__).resolve().parents[1] / "Ingenuity" / "Workshop.py"))
edits = """
    CheckBelt Rim1 Delete CheckGone Frame Undo CheckBelt Redo CheckGone Undo CheckBelt
    Belt Rim1 Pointer Frame Back CheckBelt
    Belt Rim2 Click Confirm CheckFree Frame Undo CheckBelt Redo CheckFree
    Belt Rim1 Pointer Rim2 Pointer CheckFit Frame StepBack CheckOne Rim2 Click CheckFit Back CheckFree
    Belt Rim1 Pointer Rim2 Pointer CheckFit Confirm CheckBelt Frame Undo CheckFree Redo CheckBelt Restored
""".split()


def route():
    # Continue the existing route with the refitted drive.
    seq = []
    inserted = False
    for event in ordinary["route"]().split(","):
        frame, command = event.split(":", 1)
        if command == "Genesis.BookRoute BenchCrank" and not inserted:
            inserted = True
            seq.extend(f"{int(frame) + 8*i}:Genesis.BookRoute Bench{name}" for i, name in enumerate(edits))
        seq.append(f"{int(frame) + (8*len(edits) if inserted else 0)}:{command}")
    frames = [int(event.split(":")[0]) for event in seq]
    if not inserted or frames != sorted(set(frames)):
        raise ValueError("Workshop route changed")
    return ",".join(seq)


def verify(text):
    expected = re.findall(r"Genesis.BookRoute (Bench\w+)", route())
    actual = re.findall(r"BENCH_REVIEW command=(Bench\w+) accepted=(\d+)", text)
    if actual != [(name, "1") for name in expected]:
        raise ValueError("Missing or refused Workshop controls")
    rows = re.findall(r"BENCH_BELT check=Bench(\w+) part=(\d+) mate=(\d+) loop=(\d+) rest=([\d.]+)", text)
    if [row[0] for row in rows] != [name for name in edits if name.startswith("Check")]:
        raise ValueError("Missing belt readback")
    first, second, original, length = rows[0][1:]
    if first == second or "0" in (first, second, original) or not float(length) > 0:
        raise ValueError("Invalid starter")
    fitted = [row for row in rows if row[0] == "CheckBelt"]
    for state, a, b, loop, rest in rows:
        if (a, b) != (first, second):
            raise ValueError("Different wheels after edit")
        if state == "CheckBelt":
            if loop == "0" or abs(float(rest)-float(length)) > .00001:
                raise ValueError("Belt changed length")
        elif loop != "0" or float(rest):
            raise ValueError("Unexpected installed belt")
    if any(row[3] != original for row in fitted[:-2]) or fitted[-1][3] != fitted[-2][3]:
        raise ValueError("Undo or redo changed route identity")
    drive = re.search(r"INGENUITY WINDWARD lamp_W=([\d.]+) parts=11 leads=3 mechanical_input_J=([\d.]+)", text)
    if not drive or float(drive[1]) <= .5 or float(drive[2]) <= 0:
        raise ValueError("Refitted drive did not power the lamp")
    if "LogExit: Exiting" not in text or re.search(r"Ensure condition failed|Fatal error|: Error:", text):
        raise ValueError("Unclean session")


if __name__ == "__main__":
    if len(sys.argv) == 1:
        print(route())
    else:
        verify(Path(sys.argv[1]).read_text(errors="replace"))
        print("PASS belt deletion, cancellation, refitting and undo on the wired starter")
