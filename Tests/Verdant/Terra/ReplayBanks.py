"""Build and run the frozen bank fixtures in a temporary tree from an x64 MSVC prompt.
Requires full history including Biosphere 12009798ce6008e4a010ea52e972811b42d6d994
and the Young revision a3bfaf1071d61eb0c8f8518230bfb6901607e9fd.
"""
from pathlib import Path
from tempfile import TemporaryDirectory
import io
import shutil
import subprocess
import sys
from zipfile import ZipFile

ROOT = Path(__file__).resolve().parents[3]
FIXTURE = "12009798ce6008e4a010ea52e972811b42d6d994"


def run(tmp):
    # The live woodland floor and the historical Corries inspector differ.
    data = subprocess.check_output(["git", "archive", "--format=zip", FIXTURE,
                                    "Tests/Verdant/Biosphere"], cwd=ROOT)
    with ZipFile(io.BytesIO(data)) as archive:
        archive.extractall(tmp)
    verdant = tmp / "Tests/Verdant"
    for script, arg in [("WalkReplay.py", "--passage"), ("WildwoodReplay.py", "Young")]:
        subprocess.run([sys.executable, "-B", verdant / "Biosphere" / script, tmp, arg],
                       cwd=ROOT, check=True)
    terra = verdant / "Terra"
    shutil.copytree(ROOT / "Tests/Verdant/Terra", terra)
    src = ROOT / "Source/UnwrittenLands"
    for test in ("ForestContact", "ForestGround", "BankSpan", "Cutbank"):
        for mode in (("precise",) if test == "ForestGround" else ("precise", "fast")):
            exe = tmp / (test + "-" + mode + ".exe")
            subprocess.run(["cl", "/nologo", "/EHsc", "/std:c++20", "/O2", "/fp:" + mode,
                            "/DBIOSPHERE_MARGIN", "/DBIOSPHERE_RIDGE", "/DWITH_EDITOR=0",
                            "/DUE_BUILD_DEVELOPMENT=1", "/I", tmp, "/I", terra, "/I", src,
                            "/I", src / "Landscape", "/I", src / "Verdant/Biosphere",
                            "/Fe:" + str(exe), terra / (test + ".cpp")], cwd=tmp, check=True)
            args = [tmp / "forest.bin"] if test == "ForestGround" else []
            subprocess.run([exe, *args], cwd=tmp, check=True)


if __name__ == "__main__":
    with TemporaryDirectory() as folder:
        run(Path(folder))
