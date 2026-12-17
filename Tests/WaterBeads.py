"""Compare two closed 60 Hz outlet reviews with -WaterBeadAudit -RainAudit.

Use -HideWaterBeads only on the second. Optional --baseline accepts a
prior deterministic five-face run with the original rain audit enabled.
"""
import argparse
from pathlib import Path
import re


def read(path):
    text = path.read_text(errors="replace")
    assert "GENESIS_TIDAL_FACES PASS" in text and "Log file closed" in text
    assert re.findall(r"GENESIS_FACE_THROAT face=(\d+) samples=11160 dry=0\b", text) == list("01234")
    terrain = re.findall(r"GENESIS_RAIN_COST .*?frames=(\d+).*?ground=(\d+) character=(\d+)", text)
    assert terrain and int(terrain[-1][1]) > 0
    return text, terrain


def review(path, hidden):
    text, terrain = read(path)
    events = re.findall(r"GENESIS_RAIN_WATER mode=0 frames=(\d+) probes=(\d+) creek=(\d+) ocean=(\d+) peak_beads=(\d+)", text)
    assert [row[0] for row in events] == [row[0] for row in terrain]
    last = probes = river = sea = 0
    for row in events:
        frame, count, c, o, peak = map(int, row)
        assert frame >= last and 0 <= count-probes <= 4*(frame-last)
        assert c >= river and o >= sea and c-river+o-sea <= count-probes
        assert peak <= 32
        last, probes, river, sea = frame, count, c, o
    assert river > 0 and sea > 0
    shots = re.findall(r"GENESIS_SPRAY_VIEW i=(\d+) t=([.0-9]+)", text)
    assert [int(i) for i, _ in shots] == list(range(24))
    marks = re.findall(r"GENESIS_BEAD t=([.0-9]+) x=([-.0-9]+) y=([-.0-9]+) age=([.0-9]+) hidden=(\d+)", text)
    assert {m[-1] for m in marks} == {str(int(hidden))}
    print(f"{path.name}  creek {river}  sea {sea}  probes {probes}  peak {peak}  projections {len(marks)}")
    return terrain, events, shots, [m[:-1] for m in marks]


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("visible", type=Path)
    parser.add_argument("hidden", type=Path)
    parser.add_argument("--baseline", type=Path)
    args = parser.parse_args()
    if not __debug__:
        parser.error("Assertions must be enabled")
    visible = review(args.visible, False)
    assert visible == review(args.hidden, True)
    if args.baseline:
        assert visible[0] == read(args.baseline)[1]
    print("PASS matched impact counts, camera times and projected positions. Review the images separately.")
