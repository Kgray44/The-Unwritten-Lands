"""Run the integrated performance tests with their reviewed historical source inputs.

Run from a complete Core checkout with local history. No checkout switches,
network access for fixture material, patch application or Unreal launch.
"""
from pathlib import Path
import os
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[3]
TOOLS = Path("Tools/Performance")
SRC = "Source/UnwrittenLands/"
DROP = ("Rainfall.cpp", "Water.cpp", "Creek.cpp", "CoastRain.h", "CoastGust.h", "CoastField.h",
        "Spindrift.h", "Spindrift.cpp")
CREEK = ("Creek.cpp", "CoastRill.h", "CoastShingle.h")
BEFORE_WREN = "a31d225c28dcd251dd35aa99dac4a4d82aef0802"
COAST = ("Island.cpp", "Performance/Ground/GroundProbe.h", "UI/WayfinderHUD.h",
         "UI/WayfinderPerformance.cpp", "UI/WayfinderReview.cpp", "ShoreGrid.h", "OutletGrid.h",
         "CoastLandform.h", "CoastField.h", "CoastSwell.h", "CoastRill.h", "CoastCurrent.h",
         "CoastDrainage.h", "CoastBends.h", "CoastCreek.h", "CoastSwash.h", "CoastPlume.h",
         "CoastRunoff.h", "Performance/Reach/Terms.h", "Tests/ShoreGrid.cpp",
         "Content/Python/CreekReview.py", "Tools/RiverMouth.py")
# The test and generator code always come from the checkout under review.
# Only these specific production inputs come from earlier Core revisions.
GROUPS = (
    # The O11 trial diffs target the last uninstrumented meadow. Exercise
    # them against that exact input after integrating the native observer.
    ("275f5d3cdfc53af6c4ad53484b5d415d68549ddf",
     ("Perception.TestPlants", "Perception.TestCutTrial", "Perception.TestPairRoute",
      "Perception.TestTurnWork", "Meadow.Audit.TestMeadowAudit", "Meadow.Chance.TestChance"),
     ("Horizon.h", "Meadow.cpp", "CoastRoots.h", "CoastWake.h", "CoastSteering.h",
      "UnwrittenLands.cpp", "UnwrittenLands.Build.cs", "Performance/Perception/KeyAudit.h",
      "Performance/Perception/MeadowObserver.h", "Performance/Observatory/EngineViews.h",
      "Tools/Performance/Meadow/MeadowReplay.h", "Performance/Meadow/TileBudget.h",
      "Performance/Observatory/ViewCapture.h", "Content/Python/FootSurvey.py",
      "Content/Python/CreekReview.py", "Shore.cpp", "Spindrift.cpp", "Tools/WaterContact.py",
      "Content/Python/Companion.py", "CoastField.h", "CoastLandform.h", "CoastRill.h",
      "Island.cpp", "CoastObstacle.h", "Creek.cpp", "StreamFoam.cpp", "StoneClearance.h", "Habitat.h")),
    # 080 changes the solver and cloth inputs. Retain the exact pre-Twill
    # experiment and its native harness without changing any current source.
    ("8212cf43c98d524dbdc54c1f53f334d84fec686d", ("Experience.Drape.TestDrape",),
     ("Character/ExplorerDrape.h", "Character/ExplorerTunic.h", "Character/ExplorerDynamics.h",
      "Character/Tests/ExplorerDrapeTest.cpp")),
    ("68ef625e7defa133639f120aa267e83c00dfbc9b", ("Motion.TestRunupClock",), ("Island.cpp", "Horizon.h")),
    ("8f5d1771762353aff6ad8fc33b6c2d6b95a82604", ("Channel.Nodes.TestNodePatch", "Channel.TestFlowPatch"), CREEK),
    ("c8b3ec9349bd6abc8b123ef0566e8577a3235665", ("Ground.TestGroundPatch", "Ground.TestStage"),
     (*CREEK, "Island.cpp")),
    ("a7b1574c59c4d93482b8d65da55e9fae3a886f62",
     ("Motion.TestRainWrap", "Motion.Trace.TestMotionPatch", "Motion.Trace.TestReadMotion",
      "Motion.Capacity.TestCompact"), ("CoastRain.h", "Rainfall.cpp", "Spindrift.cpp")),
    ("7f974b2564d25e4e562755d1a1bc71f5a7bfdd2f", ("Soil.TestTrialHook",),
     ("Island.cpp", "Content/Python/Companion.py")),
    ("256f3d815918c95fe8b99b9be8238f530d952a58", ("Reach.TestReach",), ("CoastRill.h", "Creek.cpp")),
    ("24200f9adaf18b52cf9913201d32e9e7957463a1", ("Motion.DropFloor.TestDropFloor",), DROP),
    ("ec337fb06842e82a50cb66fb27cb136f0f64424c", ("Motion.DropFloor.TestDropFloor",), DROP),
    (BEFORE_WREN, ("Arrival.Scratch.TestTrial", "Experience.Chart.TestChart",
                   "Ocean.Discharge.TestDischarge", "Ocean.OutletGrid.TestGrid", "Ocean.Rings.TestRings"), COAST),
    # 069 introduced production slot accounting and changed the ticket loop.
    # Keep the original comparison on the last reviewed uninstrumented loop.
    ("1a444b30b9f3412d560dd6b2e3a6b49f6e15ff84", ("Motion.SurfaceDemand.TestTrial",),
     ("Rainfall.cpp", "CoastRain.h", "Spindrift.h", "Horizon.h")),
    # The 075 observer branch includes the exact 075 gameplay inputs plus
    # KeyAudit.h. 076 adds a different surface batch and changes the survey.
    ("1b23ce2de57e6c2db64d359be7c170d2f7ef276e",
     ("Perception.TestKeys", "Perception.TestLimbTrial", "Perception.TestMeadowReplay",
      "Perception.TestStages", "Perception.TestWarmBytes"),
     ("Horizon.h", "Meadow.cpp", "CoastRoots.h", "CoastWake.h", "CoastSteering.h",
      "UnwrittenLands.cpp", "UnwrittenLands.Build.cs", "Performance/Perception/KeyAudit.h",
      "Performance/Perception/MeadowObserver.h", "Performance/Observatory/EngineViews.h",
      "Tools/Performance/Meadow/MeadowReplay.h", "Performance/Meadow/TileBudget.h",
      "Performance/Observatory/ViewCapture.h", "Content/Python/FootSurvey.py",
      "Content/Python/CreekReview.py", "Shore.cpp", "Spindrift.cpp", "Tools/WaterContact.py")),
    # 077 uses its own per-update wetness implementation. Exercise the
    # original lazy experiment only against the reviewed 076 sources.
    ("1bd75f92eb6310d196c6be4f3a6a702220529883", ("Ocean.TestFoamWetness",),
     ("Horizon.h", "Creek.cpp", "StreamFoam.cpp", "Spindrift.h", "Spindrift.cpp",
      "CoastClimate.cpp", "CoastClimate.h", "CoastRain.h", "CoastFleck.h", "CoastPlume.h",
      "CoastRunoff.h", "CoastRill.h", "Water.cpp", "Island.cpp", "Shore.cpp", "Meadow.cpp",
      "CoastGust.h", "CoastField.h")),
)


def plan(root):
    names = {".".join(p.relative_to(root/TOOLS).with_suffix("").parts)
             for p in (root/TOOLS).rglob("Test*.py")}
    historical = {m for _, modules, _ in GROUPS for m in modules}
    missing = historical-names
    if missing:
        raise ValueError("Integrated historical test modules missing: "+", ".join(sorted(missing)))
    current = sorted(names-historical)
    if not current:
        raise ValueError("No current tests found")
    return current


def git(*args):
    return subprocess.check_output(["git", "--no-lazy-fetch", *args], cwd=ROOT)


def stage(directory, revision, modules, files):
    # No engine, LFS, content packages or arbitrary checkout files.
    packages = {m.split(".")[0] for m in modules}
    paths = [p.relative_to(ROOT) for package in sorted(packages) for p in (ROOT/TOOLS/package).rglob("*.py")]
    if "Perception" in packages:
        # ViewTrial locates its checked module relative to its own file.
        paths.append(TOOLS/"Observatory/ViewTrial.py")
    if "Arrival" in packages:
        paths.append(Path(SRC+"Performance/Arrival/Scratch.h"))
    if "Ocean" in packages:
        paths.append(TOOLS/"Ocean/OutletGrid/Rows.inl")
    if "Experience.Drape.TestDrape" in modules:
        paths.append(TOOLS/"Experience/Drape/Replay.cpp")
    if "Ocean.TestFoamWetness" in modules:
        paths.append(TOOLS/"Ocean/FoamProof.inl")
    if len(paths) > 100:
        raise ValueError("Review fixture size")
    total = 0

    def write(path, data):
        nonlocal total
        total += len(data)
        if len(data) > 256*1024 or total > 2*1024*1024 or data.startswith(b"version https://git-lfs"):
            raise ValueError("Unexpected fixture size or LFS pointer")
        target = directory/path
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open("xb") as stream:
            stream.write(data)

    for path in paths:
        source = ROOT/path
        if not source.resolve().is_relative_to(ROOT):
            raise ValueError("Unexpected source path")
        with source.open("rb") as stream:
            write(path, stream.read(256*1024+1))
    if "Reach" in packages:
        # The original helper predates the 067 Impact field. Never mix its
        # legacy Vertex with the installed 067 comparator.
        write(SRC+"Performance/Reach/Terms.h", git("cat-file", "blob", "fe959ebc4f6da0a1e53240ccb6381a441cac179f"))
    wanted = {name if name.startswith(("Content/", "Tests/", "Tools/")) else SRC+name for name in files}
    entries = {}
    for line in git("ls-tree", "--full-tree", "-rl", revision, "--", *sorted(wanted)).decode().splitlines():
        info, path = line.split("\t")
        mode, kind, key, size = info.split()
        if mode != "100644" or kind != "blob" or path not in wanted or int(size) > 256*1024:
            raise ValueError("Unexpected historical input")
        entries[path] = (key, int(size))
    if set(entries) != wanted or sum(n for _, n in entries.values())+total > 2*1024*1024:
        raise ValueError("Incomplete or oversized historical inputs")
    for path, (key, _) in entries.items():
        write(path, git("cat-file", "blob", key))


def run():
    current = plan(ROOT)
    errors = []
    env = dict(os.environ, PYTHONPATH=str(ROOT), PYTHONDONTWRITEBYTECODE="1", GIT_NO_LAZY_FETCH="1")

    def group(label, directory, modules, settings):
        print(label, len(modules), "modules", flush=True)
        result = subprocess.run([sys.executable, "-B", str(Path(__file__).resolve()), "--suite", *modules],
                                cwd=directory, env=settings)
        if result.returncode:
            errors.append(label)

    group("current", ROOT, current, env)
    for rev, modules, files in GROUPS:
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            stage(directory, rev, modules, files)
            locations = [str(directory), str(ROOT)]
            if rev == BEFORE_WREN:
                locations.append(str(ROOT/"Tools"))
            if modules == ("Motion.TestRunupClock",):
                # This original script imports RunupClock as a sibling.
                locations.insert(0, str(directory/TOOLS/"Motion"))
            settings = dict(env, PYTHONPATH=os.pathsep.join(locations))
            if modules[0].split(".")[0] in ("Channel", "Ground"):
                # These two replay generators read additional exact objects.
                settings["GIT_DIR"] = os.fsdecode(git("rev-parse", "--absolute-git-dir").strip())
            group("historical "+rev[:7], directory, modules, settings)
    if errors:
        raise SystemExit("Failed groups: "+", ".join(errors))


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--suite":
        names = ["Tools.Performance."+m for m in sys.argv[2:]]
        suite = unittest.defaultTestLoader.loadTestsFromNames(names)
        for name in names:
            module = sys.modules.get(name)
            if module and not Path(module.__file__).resolve().is_relative_to(Path.cwd().resolve()):
                raise SystemExit("Unexpected test module location: "+name)
        result = unittest.TextTestRunner().run(suite)
        if not names or not result.testsRun or result.skipped or not result.wasSuccessful():
            sys.exit(1)
    elif len(sys.argv) == 1:
        run()
    else:
        raise SystemExit(__doc__)
