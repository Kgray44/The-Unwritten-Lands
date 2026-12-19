"""Compare the same timed book walk before and after background preparation.

Run with python -B Tests/Verdant/ReturnWoods.py <Evidence> Grove135B Grove136A.
Frame margins are for the scripted journey, not a guarantee about player input.
"""
import re
import sys
from pathlib import Path

from YoungWoods import Package, early, verify


def read(path, prepared):
    visits = path.read_text(errors="replace").split("VALLEY_GENESIS recipe=8")[1:]
    assert len(visits) == 2
    for block in visits:
        block = block.split("CsvExecCommand : Input.+key N", 1)[0]
        first = block.index("CsvExecCommand : Input.+key W")
        receipt = re.findall(r"WILDWOOD_(?:REGROWTH|COPSE|EXTRA layer=Juvenile|DRIFTS|BRAKES) "
                             r"proposed=\d+ added=\d+ ids=[0-9a-f]+", block)
        assert len(receipt) == 5
        saplings, = re.findall(r"WOODLAND_MIDSTORY ready=1 .*? ids=[0-9a-f]+", block)
        receipt.append(saplings)
        if prepared:
            assert Package.prepared_woodland(block)
            assert not Package.prepared_woodland(block.replace("WOODLAND_PLAN ready=1 complete=1",
                                                               "WOODLAND_PLAN ready=1 complete=0"))
            assert not Package.prepared_woodland(block + " WOODLAND_PLAN ready=1 complete=1 ")
            assert block.index("WOODLAND_YOUNG_READY ") < first and block.index("LANDSCAPE ready ") < first
        else:
            assert not Package.prepared_woodland(block)

        # Log frame prefixes wrap every thousand frames. This route's
        # two finish events are each within half a cycle of first input.
        def frame(mark):
            row = block[block.rfind("\n", 0, block.index(mark))+1:]
            return int(re.match(r"\[.*?\]\[\s*(\d+)\]", row)[1])

        start = frame("CsvExecCommand : Input.+key W")
        ticks = tuple((start - frame(key) + 500) % 1000 - 500
                      for key in ("LANDSCAPE ready ", "WOODLAND_YOUNG_READY "))
        if prepared:
            assert min(ticks) > 0, ticks
        yield receipt, ticks


if __name__ == "__main__":
    root = Path(sys.argv[1])
    for destination in sys.argv[4:] or early:
        before, after = (root / f"118-{destination}Walk{tag}.log" for tag in sys.argv[2:4])
        verify(before, destination)
        verify(after, destination)
        for label, (original, old), (current, new) in zip(
                ("arrival", "return"), read(before, False), read(after, True), strict=True):
            assert original == current, (destination, label, original, current)
            print(destination, label, "ticks before W (floor, young)", old, "->", new)
