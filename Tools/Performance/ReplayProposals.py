"""Replay archived proposals on their actual inputs, never on the live project.
Run python -B Tools/Performance/ReplayProposals.py in a full clone.
Fetch refs/pull/40/head and refs/pull/51/head if the commits are missing.
"""
import io
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[2]
SWEEP = "007a4b266af27aef6a82deca4590250718fb5f7a"
READOUT = "601635c1a09995c412a6cfa1a0830a43b6992cd4"
ROUTE = "75239fd35040de8fe1865b6a4eed1fd5f1798f2d"


def unpack(folder, revision, *paths):
    data = subprocess.check_output(["git", "archive", "--format=zip", revision, "--", *paths], cwd=ROOT)
    with ZipFile(io.BytesIO(data)) as archive:
        archive.extractall(folder)


def replay(base, tools, *suites):
    with TemporaryDirectory() as folder:
        unpack(folder, base, "Content/Python", "Source", "Tests", "Tools", "Config", "UnwrittenLands.uproject")
        if base != tools:
            unpack(folder, tools, "Tools/Performance", "Source/UnwrittenLands/Performance")
        # git apply --check must see the extracted project as its own root.
        subprocess.run(["git", "init", "-q"], cwd=folder, check=True)
        subprocess.run([sys.executable, "-B", "-m", "unittest",
                        *["Tools.Performance." + name for name in suites]], cwd=folder, check=True)


if __name__ == "__main__":
    replay(SWEEP, SWEEP, "Meadow.RootSweep.TestRootSweep")
    replay(READOUT, READOUT, "Perception.TestGameReadout")
    replay(ROUTE, READOUT, "Perception.TestPairRoute", "Perception.TestPlants")
