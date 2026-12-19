"""Generate and verify a fresh solo BookRoute for the actual displayed build.
Run at 24 Hz for 18s with -BookRoute -CoveMenuReview in an isolated review profile.
Pass log path, screenshot directory, and (for Windows) the matching job receipt.
"""
import json
from pathlib import Path
import re
import sys


def route():
    # Wrap to Exit then Settings, independent of the optional camera/wardrobe rows.
    steps=[(205,"Up"),(211,"Up"),(220,"Enter"),(240,"Frame")]
    steps.extend((250+n*5,"Down") for n in range(7))
    steps.extend([(297,"Frame"),(300,"Enter"),(325,"Frame"),
                  (334,"Down"),(352,"Frame"),(365,"Escape"),(385,"Frame")])
    return steps


def verify(text,job=None):
    assert "LogExit: Exiting." in text and not re.search(r"Fatal error|: Error:|Ensure condition",text)
    assert re.findall(r"GENESIS_BOOK key=(\w+) handled=1",text)==[k for _,k in route() if k!="Frame"]
    label,revision=("Editor preview","Unnumbered") if not job else (f"Build {job['id']}",job['sha'][:8])
    assert re.findall(r"GENESIS_BUILD ([^\r\n]+)",text)==[f"{label} revision={revision}"]
    assert re.findall(r"GENESIS_DEVELOPER heading=([^\r\n]+)",text)==[
        f"{label} caption=DEVELOPER     /     {revision}"]
    return label,revision


if __name__=="__main__":
    if len(sys.argv)==1:
        print(",".join(f"{n}:Genesis.BookRoute {k}" for n,k in route()))
    else:
        log=Path(sys.argv[1]).read_text(errors="replace")
        job=json.loads(Path(sys.argv[3]).read_text()) if len(sys.argv)>3 else None
        label,revision=verify(log,job)
        photos=sorted(Path(sys.argv[2]).glob("ScreenShot*.png"))
        assert len(photos)==5
        for photo in photos:
            with photo.open("rb") as stream:
                assert stream.read(24)[16:24]==bytes.fromhex("00000500000002d0")
        print(label,revision,"Inspect heading before and after focus moves",photos[2],photos[3])
