"""Run in an x64 VS developer shell. No Unreal, live saves or network."""
from pathlib import Path
import argparse
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
source = root / "Source" / "UnwrittenLands"
p = argparse.ArgumentParser(description=__doc__)
p.add_argument("--touchstone", help="Optional local commit with FieldActions and SharedPage")
p.add_argument("--continuum", help="Optional local commit with WaymarkView")
p.add_argument("--tailor", help="Optional local commit with the Tailor window hook")
p.add_argument("--keepsake", help="Local commit with page access and display checks")
p.add_argument("--embodiment", help="Local commit with the reading pose")
p.add_argument("--fellowship", help="Local commit with visit authorization for an isolated guest")
p.add_argument("--echoes", help="Local commit with the original working mill interior")
p.add_argument("cases", nargs="*")
args = p.parse_args()


def git(*command):
    return subprocess.check_output(["git", "--no-lazy-fetch", *command], cwd=root)


def borrow(directory, name, ref, headers):
    # Private temporary overlay for exact local owner headers. Never switch
    # or build in someone else's worktree. Relative includes fall back to main.
    sha = git("rev-parse", "--verify", "--end-of-options", ref+"^{commit}").decode().strip()
    print(name, sha, flush=True)
    dest = directory / name
    dest.mkdir()
    for h in headers:
        spec = f"{sha}:Source/UnwrittenLands/{name}/{h}.h"
        if int(git("cat-file", "-s", spec)) > 128*1024:
            raise ValueError(spec)
        (dest / (h+".h")).write_bytes(git("show", spec))


with tempfile.TemporaryDirectory(prefix="hearth-") as tmp:
    out = Path(tmp)
    options = []
    if args.touchstone:
        borrow(out, "Touchstone", args.touchstone, ["FieldActions", "Intent", "Companionship", "SharedPage", "Seated"])
        options.append("/DHEARTH_TOUCHSTONE")
    if args.continuum:
        borrow(out, "Continuum", args.continuum, ["WaymarkView"])
        options.append("/DHEARTH_CONTINUUM")
    if args.fellowship:
        if not args.continuum:
            p.error("The separate visitor trial needs --continuum")
        borrow(out, "Fellowship", args.fellowship, ["Visit"])
        options.append("/DHEARTH_FELLOWSHIP")
    if args.echoes:
        borrow(out, "Echoes", args.echoes, ["Willowbend", "MillHistory", "Drive", "Reach", "Interior"])
        options.append("/DHEARTH_ECHOES")
    if args.tailor:
        borrow(out, "Tailor", args.tailor, ["Fitting", "Return", "Sew", "Textile"])
        options.append("/DHEARTH_TAILOR")
    if args.keepsake or args.embodiment:
        if not (args.touchstone and args.keepsake and args.embodiment):
            p.error("The joint reading trial needs Touchstone, Keepsake and Embodiment")
        borrow(out, "Keepsake", args.keepsake, ["ObjectHistory", "SpringPage", "Reading", "JournalLink"])
        borrow(out, "Character", args.embodiment, ["ExplorerSeat", "ExplorerReading"])
        options.append("/DHEARTH_READING")
    tests = sorted(Path(__file__).resolve().parent.glob("*.cpp"))
    if args.cases:
        tests = [case for case in tests if case.stem in args.cases]
        if {case.stem for case in tests} != set(args.cases):
            raise ValueError("Unknown case")
    for case in tests:
        subprocess.run(["cl.exe", "/nologo", "/W4", "/WX", "/permissive-", "/std:c++20",
                        "/EHsc", "/utf-8", "/I"+tmp, "/I"+str(source), "/I"+str(source/"Hearth"),
                        *options, case], cwd=out, check=True)
        for role in ([[], ["host"], ["guest"]] if case.stem == "Return" else [[]]):
            subprocess.run([out/(case.stem+".exe"), *role], cwd=out, check=True, timeout=20)
        if case.stem == "Return" and args.fellowship:
            # Only the host loads private.bin. The separate visitor consumes
            # approved display data over stdin with its own empty working dir.
            guest = out / "visitor"
            guest.mkdir()
            with subprocess.Popen([out/"Return.exe", "publish"], cwd=out,
                                  stdout=subprocess.PIPE) as host:
                try:
                    subprocess.run([out/"Return.exe", "observe"], cwd=guest, stdin=host.stdout,
                                   check=True, timeout=20)
                    host.wait(timeout=5)
                    if host.returncode:
                        raise subprocess.CalledProcessError(host.returncode, host.args)
                finally:
                    if host.poll() is None:
                        host.kill()
