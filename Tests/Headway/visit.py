"""Private paired test. Run in an x64 VS developer shell with a disposable scratch parent."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[2]
PINS = {
    "5eab0f739a8b420f7192096902ed4ce938bf3327": ["Echoes/MillHistory.h", "Echoes/Willowbend.h"],
    "2a33a8c798da9d605930fbcb376ebde8d6d9972b": ["Fellowship/Visit.h"],
    "102592add36273a62c48f5227bab84645525a3f2": [
        "Touchstone/SharedPage.h", "Touchstone/Companionship.h", "Touchstone/Intent.h", "Touchstone/Seated.h"],
    "0137dd5dfc35f273d7cf38dbfc05e8cb9919f6fe": [
        "Character/ExplorerSeat.h", "Homestead/HomeIntent.h", "UI/WayfinderII/FieldOffer.h",
        *["Quartermaster/" + name + ".h" for name in (
            "InstallationReceipt", "InstalledMembers", "IndividualHistory", "QuartermasterRecords",
            "CargoJourney", "SupplyOrder", "TransportMath", "PackGraph", "TravelFit")]],
}


def run(out):
    total = 0
    for revision, names in PINS.items():
        for name in names:
            path = Path("UnwrittenLands") / name
            data = subprocess.check_output(
                ["git", "--no-lazy-fetch", "show", f"{revision}:Source/{path.as_posix()}"], cwd=ROOT)
            total += len(data)
            if total > 2 * 1024**2:
                raise RuntimeError("Oversize header set")
            (out / path).parent.mkdir(parents=True, exist_ok=True)
            (out / path).write_bytes(data)
    env = dict(os.environ, TEMP=str(out), TMP=str(out))
    for name in ("Willowbend", "Visit"):
        subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/EHsc", "/W4", "/WX", "/utf-8",
                        "/permissive-", "/I" + str(out), ROOT / "Tests" / "Headway" / f"{name}.cpp"],
                       env=env, cwd=out, check=True)
    author = out / "author.book"
    for phase in ("ford", "mill", "return", "verify"):
        subprocess.run([out / "Willowbend.exe", phase, author], cwd=out, check=True)
    before = author.read_bytes()
    for phase in ("invite", "visit", "rejoin"):
        subprocess.run([out / "Visit.exe", phase], cwd=out, check=True)
        if author.read_bytes() != before:
            raise RuntimeError("An invitation modified the author's notebook")
    print("PASS 7 processes, private author record unchanged through the paired visit")


if __name__ == "__main__":
    parent = Path(sys.argv[1]).resolve(strict=True)
    if parent.is_relative_to(ROOT):
        raise SystemExit("Choose a scratch parent outside the checkout")
    with tempfile.TemporaryDirectory(dir=parent, prefix="visit-") as folder:
        run(Path(folder))
