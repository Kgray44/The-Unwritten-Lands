"""Run from repo root: python -B Tests/Foundry/RunBeam.py <private-build-directory> --base <exclusive-base>.

One portable target only. No Unreal, live submission, claim, worker or game save.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import time

REPO = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(REPO / "Tools"))
import Foundry


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def launch(exe, profile, cases, result, rejection=None):
    check(digest(exe) == result["binary"], "binary changed")
    start = time.time_ns()
    with subprocess.Popen([exe, *cases], cwd=profile, stdout=subprocess.PIPE,
                          stderr=subprocess.PIPE, text=True) as child:
        try:
            out, err = child.communicate(timeout=20)
        except subprocess.TimeoutExpired:
            child.kill()  # Only this portable child, in its disposable profile.
            child.communicate()
            raise
    lines = out.splitlines()
    ready, revision = lines[0].split()
    startup = (int(ready) - start) / 1e6
    check(startup >= 0 and revision == result["revision"], "clock drift or stale build")
    record = dict(profile=profile.name, cases=cases, pid=child.pid, started_ns=start,
                  startup_ms=startup, exit=child.returncode, observations=lines[1:], error=err.strip())
    result["processes"].append(record)
    if rejection:
        check(child.returncode == 1 and err.strip() == rejection and len(lines) == 1,
              f"expected rejection {rejection!r}, got {record}")
    else:
        check(child.returncode == 0 and not err and [s.split()[0] for s in lines[1:]] == cases,
              f"missing, failed or reordered case: {record}")
    return record


def pair(exe, directory, order, grouped, result):
    directory.mkdir()
    runs = []
    for cases in ([order] if grouped else [[name] for name in order]):
        runs.append(launch(exe, directory, cases, result))
    writer = next(run for run in runs if "write" in run["cases"])
    snapshots = {p.name: digest(p) for p in directory.iterdir()}
    check(len(snapshots) == 7, "missing or unexpected profile records")
    reader = launch(exe, directory, ["read"], result)
    check(reader["pid"] != writer["pid"] and reader["started_ns"] > writer["started_ns"],
          "fresh read identity unavailable")
    check(snapshots == {p.name: digest(p) for p in directory.iterdir()}, "read mutated records")
    result["profiles"][directory.name] = snapshots
    return sum(run["startup_ms"] for run in runs + [reader])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--base", required=True, help="exclusive parent of the submitted range")
    args = parser.parse_args()
    output = args.output.resolve()
    check(Path.cwd() == REPO and not output.is_relative_to(REPO) and
          not output.is_relative_to(Foundry.ROOT.resolve()), "use private output outside repo and queue")
    check(not Foundry.git("status", "--porcelain", "--", "Tests/Foundry", "Tools/Foundry.py",
                          "Source/UnwrittenLands/Quartermaster"), "commit portable inputs first")
    revision = Foundry.git("rev-parse", "HEAD")
    base = Foundry.git("rev-parse", "--verify", "--end-of-options", args.base + "^{commit}")
    delta = Foundry.delta(REPO, base, revision)
    check(any(path.startswith("Tests/Foundry/") for path in delta), "range omits beam test")
    build = output / "build"
    subprocess.run(["cmake", "-S", "Tests/Foundry", "-B", build,
                    "-DBEAM_REVISION=" + revision], check=True)
    subprocess.run(["cmake", "--build", build, "--config", "Release",
                    "--target", "FoundryBeam", "--parallel", "1"], check=True)
    exe = build / "Release/FoundryBeam.exe" if sys.platform == "win32" else build / "FoundryBeam"
    check(Foundry.git("rev-parse", "HEAD") == revision, "checkout changed during build")
    root = Path(tempfile.mkdtemp(prefix="beam-", dir=output))
    sample = Foundry.submit(argparse.Namespace(
        project="Foundry", base=base, head=revision, sample=True,
        description="Prepared beam custody and installation", checks="Portable C++20 only",
        tests=["PreparedBeam"], assets=[], depends=[], expected="One original member after restart",
        route="Rack to site to assembly, cold read", rollback="Omit test target",
        compatibility="Portable offline only", profile="isolated"), root=root)
    directory = root / "Results" / sample.stem / "101"
    directory.mkdir(parents=True)
    result = dict(submission=sample.stem, base=base, revision=revision, binary=digest(exe), object=101,
                  kind="portable-sample", profiles={}, processes=[], comparisons=[], complete=False)
    try:
        for n, order in enumerate((["fault", "write"], ["write", "fault"])):
            times = {}
            # Alternate precedence to avoid always charging the first launch to one side.
            for grouped in (bool(n), not n):
                name = "grouped" if grouped else "separate"
                times[name] = pair(exe, directory / (name + str(n)), order, grouped, result)
            times["saved_ms"] = times["separate"] - times["grouped"]
            result["comparisons"].append(times)
        check(all(v == result["profiles"]["grouped0"] for v in result["profiles"].values()),
              "grouping or case order changed custody")
        damaged = directory / "damaged"
        shutil.copytree(directory / "grouped0", damaged)
        receipt = damaged / "receipt.bin"
        receipt.write_bytes(receipt.read_bytes()[:-1])
        launch(exe, damaged, ["read"], result, rejection="receipt.bin")
        # A well-formed pre-install stack cannot confirm the later installation.
        stale = directory / "stale"
        shutil.copytree(directory / "grouped0", stale)
        shutil.copyfile(stale / "delivered.bin", stale / "site.bin")
        launch(exe, stale, ["read"], result, rejection="delivery chain broken")
        result["complete"] = True
    finally:
        Foundry.write(directory / "result.json", result)
        print(directory / "result.json")
    print(json.dumps(result["comparisons"]))


if __name__ == "__main__":
    main()
