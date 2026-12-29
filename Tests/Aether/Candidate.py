"""Optional, private header overlay only. Fetch specified PR heads first."""
from pathlib import Path
import subprocess
import tempfile
import shutil

root = Path(__file__).resolve().parents[2]
src = Path("Source/UnwrittenLands")
overlays = {
    "ffa801440e8b51c4b3859bfd74559eff9f2c97c4": ["Homestead/HomePhysics.h", "Homestead/HomeSpan.h", "Artisan/BankGather.h", "Architect/Beam.h"],
    "ec6cef97313af44891b39534b9e9eb473d1a2f03": ["Compass/" + h + ".h" for h in ("WorldRules", "Registry", "Settings", "Units")],
    "57776633ad5cc33dc35403f958f382d1973c7d37": ["Kestrel/LivingAir.h"],
}
with tempfile.TemporaryDirectory() as temp:
    out = Path(temp)
    for path in ["Tools/Aether.py", "Tests/Aether", src / "Aether", src / "Kestrel",
                 src / "Verdant/Arbor/Stand.h", src / "Verdant/Arbor/StandingCut.h", src / "Hydrology/Section.h", src / "Hydrology/RunOfRiver.h", src / "Hydrology/PortV1.h", src / "Hydrology/ShaftPort.h",
                 src / "Performance/Reach/Terms.h", *(p.relative_to(root) for p in (root/src).glob("Coast*.h")), src / "Driftwood", src / "Engineering", src / "Artisan", src / "Quartermaster", src / "Homestead"]:
        if (root / path).is_dir():
            shutil.copytree(root / path, out / path)
        else:
            (out / path).parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(root / path, out / path)
    (out / src / "Verdant").mkdir(exist_ok=True)
    shutil.copy2(root / src / "Verdant/CanopyWind.h", out / src / "Verdant")
    for pin, paths in overlays.items():
        for path in paths:
            (out / src / path).parent.mkdir(parents=True, exist_ok=True)
            (out / src / path).write_bytes(subprocess.check_output(
                ["git", "show", f"{pin}:{src}/{path}"], cwd=root))
    subprocess.run(["python3", "Tools/Aether.py", "--candidate"], cwd=out, check=True)
