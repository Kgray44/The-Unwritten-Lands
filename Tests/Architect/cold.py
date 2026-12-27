"""Specialist fixture only. Arguments: executable, Artisan cut, Continuum tests, scratch."""
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

exe, cut, tests, scratch = [Path(p).resolve(strict=True) for p in sys.argv[1:]]
sys.path.insert(0, str(tests))
from cold_return import synthetic

started = 0


def start(mode, trial, fault="ok"):
    global started
    started += 1
    return subprocess.Popen([exe, mode, role, f"{started}.stage", fault], cwd=trial)


def step(mode, trial, fault="ok", want=0):
    result = start(mode, trial, fault).wait(timeout=20)
    if result != want:
        raise RuntimeError((mode, trial, fault, want, result))


for role in ("forward", "reverse"):
    for control in ("before", "after", "damage", "race"):
        with TemporaryDirectory(dir=scratch) as private:
            folder = Path(private)
            legacy = synthetic()
            (folder / "legacy.sav").write_bytes(legacy)
            (folder / "cut.bin").write_bytes(cut.read_bytes())
            step("prepare", folder)
            step("old", folder)
            prior = (folder / "1.visible").read_bytes()
            if control == "race":
                pair = [start("fit", folder) for _ in range(2)]
                if sorted(p.wait(timeout=20) for p in pair) != [0, 42]:
                    raise RuntimeError("expected exactly one publication")
            else:
                step("fit", folder, control, {"before": 71, "after": 72, "damage": 0}[control])
                if control != "after":
                    if (folder / "2.visible").exists():
                        raise RuntimeError("unexpected publication")
                    step("old", folder)
                    step("fit", folder)
            installed = (folder / "2.visible").read_bytes()
            step("retry", folder)
            step("rejoin", folder)
            if control == "race":
                step("roof", folder)
                step("cover", folder)
            for name, expected in (("1.visible", prior), ("2.visible", installed), ("legacy.sav", legacy)):
                if (folder / name).read_bytes() != expected:
                    raise RuntimeError(f"{name} changed during replay")
            print(f"PASS {role} {control} {len(prior)} -> {len(installed)} bytes", flush=True)
print(f"PASS {started} processes")
