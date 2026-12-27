"""Process loss at operation 778. Supply Willowbend.exe and a private scratch root."""
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory


def check(condition, message):
    if not condition:
        raise RuntimeError(message)


def main(exe, scratch):
    # Unique stage files and one publication slot per disposable host. A retry
    # before publication starts from the same immutable pre-cut stock fixture.
    for mode in ("before", "after", "race"):
        with TemporaryDirectory(dir=scratch) as path:
            folder = Path(path)
            visible = folder / "778.accepted"

            def invoke(*args):
                return subprocess.run([exe, *args], cwd=folder, timeout=30,
                                      stdout=subprocess.DEVNULL, check=False).returncode

            def cut(name, fault="none"):
                return invoke("trial", name, visible.name, fault)

            if mode == "race":
                with ThreadPoolExecutor(max_workers=2) as pool:
                    codes = sorted(pool.map(cut, ("first.stage", "second.stage")))
                check(codes == [0, 42], ("expected a single winner", codes))
            elif mode == "before":
                check(cut("cut.stage", mode) == 71, "missing pre-publication exit")
                check(not visible.exists(), "interrupted cut leaked")
                check(cut("retry.stage") == 0, "retry could not publish")
            else:
                check(cut("cut.stage", mode) == 72, "missing lost reply")

            # A hard link to a stale stage must not be able to replace the winner.
            image = visible.read_bytes()
            check(cut("late.stage") == 42, "late writer was accepted")
            for _ in range(2):
                check(invoke("read", visible.name) == 0, "cold replay failed")
                check(visible.read_bytes() == image, "accepted generation changed")
            print(f"PASS 778 {mode}, one {len(image)} byte image, two cold replays")


if __name__ == "__main__":
    main(*(Path(arg).resolve(strict=True) for arg in sys.argv[1:]))
