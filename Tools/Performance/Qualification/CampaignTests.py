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
# The test and generator code always come from the checkout under review.
# Only these specific production inputs come from earlier Core revisions.
GROUPS = (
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
    package = modules[0].split(".")[0]
    paths = [p.relative_to(ROOT) for p in (ROOT/TOOLS/package).rglob("*.py")]
    if package == "Reach":
        paths.append(Path(SRC+"Performance/Reach/Terms.h"))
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
    wanted = {name if name.startswith("Content/") else SRC+name for name in files}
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
