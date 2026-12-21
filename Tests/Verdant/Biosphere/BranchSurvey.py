"""Run the two detached branch surveys under the Core lease in an MSVC environment."""
import hashlib
import os
from pathlib import Path
import re
import subprocess
import sys


def run(archive, bend, output):
    signal = Path(os.environ["UNWRITTEN_REVIEW_YIELD"])
    source = Path(__file__).resolve().parent
    root = source.parents[2]
    receipts = (root / "docs/returns/Verdant/Biosphere/Reiteration.md").read_text(encoding="utf8")
    for path in [archive / ("WildwoodMixed" + tag + ".csv") for tag in ("Late","Wood","Floor")] + [bend]:
        digest, = re.findall(r"^\| " + re.escape(path.name) + r" \| ([0-9a-f]{64}) \|$", receipts, re.M)
        with path.open("rb") as stream:
            h = hashlib.sha256()
            for block in iter(lambda: stream.read(1048576), b""):
                h.update(block)
        if h.hexdigest() != digest:
            raise ValueError(path)

    def execute(label, argv):
        if signal.exists():
            raise SystemExit(75)
        with (output / (label + ".log")).open("xb") as log:
            subprocess.run(argv, cwd=root, stdout=log, stderr=subprocess.STDOUT, check=True, timeout=180)
        print(label, "PASS", flush=True)

    output.mkdir(exist_ok=False)
    replay = output / "Replay"
    execute("placement", [sys.executable, "-B", source / "WalkReplay.py", replay, "--passage"])
    exe = output / "Reiteration.exe"
    execute("compile", ["cl.exe", "/nologo", "/std:c++20", "/permissive-", "/EHsc", "/fp:precise",
                        "/Od", "/UNDEBUG", "/I"+str(replay), "/ISource/UnwrittenLands",
                        "/ISource/UnwrittenLands/Landscape", "/Fo"+str(output/"Reiteration.obj"),
                        "/Fe"+str(exe), source/"Reiteration.cpp"])
    execute("boundary", [exe])
    for edition in ("11202","11201"):
        execute(edition, [exe, "wildwood", archive, bend, edition, "cells"])
        with (output / (edition+".log")).open(encoding="ascii") as rows:
            result, = [r for r in rows if r.startswith("R112_SURVEY_ONLY live=0 parents=7a44f0a524e30890 directions=10080 ")]
            print(result.strip())


if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit("BranchSurvey.py Canopy2e74 ForestLight171Bend.log fresh-directory")
    run(*(Path(arg).resolve() for arg in sys.argv[1:]))
