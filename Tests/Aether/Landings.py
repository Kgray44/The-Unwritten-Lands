"""Independent process controls for every solo airship landing site."""
from pathlib import Path
from tempfile import TemporaryDirectory
from subprocess import run
import itertools
import shutil

root = Path(__file__).resolve().parents[2]
source = root / "Source/UnwrittenLands"
compiler = shutil.which("g++") or shutil.which("clang++")
if not compiler:
    raise SystemExit("Install a C++20 compiler.")
with TemporaryDirectory() as tmp:
    exe = Path(tmp) / "walk"
    run([compiler, "-std=c++20", "-Wall", "-Wextra", "-Werror",
         "-DTUL_PORTABLE_HYDROLOGY=1", "-I", source, source/"Aether/FirstLight.cpp",
         root/"Tests/Aether/Walk.cpp", "-o", exe], check=True)

    def play(name,commands):
        result=run([exe,Path(tmp)/name],check=True,text=True,input="\n".join([*commands,"quit"])+"\n",capture_output=True)
        return result.stdout
    for x,y in itertools.product(range(-2,3),range(2)):
        name=f"spot{x}{y}"
        path=["awakening","prepared","rig deck","board deck 100","launch ship"]
        path+=["fly fore" if x>0 else "fly aft","advance 2"]*abs(x)
        if y:path+=["fly right","advance 2"]
        path+=["land ship","leave deck","save"]
        wrote=play(name,path)
        assert "Refused:" not in wrote and "> Saved" in wrote
        expect=f"deck ({x},{y}) m landed | 0 kg aboard"
        source=2500-1227-145*(abs(x)+y)
        for i in range(2):
            after=play(name,["resume","launch ship","save"])
            assert expect in after and f"rig {source} J" in after and "Take the helm" in after and "Saved" in after
    print("PASS all ten landing sites x two independent unoccupied rereads")
