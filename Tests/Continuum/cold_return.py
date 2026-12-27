"""Private process-level test. Use only a disposable legacy copy with --legacy."""
import argparse
from hashlib import sha256
from pathlib import Path
from struct import pack
import subprocess
import tempfile


def u32(n):
    return pack("<I", n)


def name(s):
    return u32(len(s) + 1) + s.encode("ascii") + b"\0"


def prop(key, kind, value, shape=None):
    tag = name(kind + "Property") + u32(int(bool(shape)))
    if shape:
        tag += name(shape[0]) + u32(1) + name(shape[1]) + u32(0)
    return name(key) + tag + u32(len(value)) + bytes([8 if key == "WorldId" else 0]) + value


def synthetic():
    # Standalone tag fixture for machines without a disposable engine save.
    header = b"GVAS" + u32(3) + bytes(18) + name("fixture") + u32(3) + u32(0)
    recipe = prop("Version", "Int", u32(7)) + name("None")
    return (header + name("/Script/UnwrittenLands.Waymark") + b"\0"
            + prop("Schema", "Int", u32(1))
            + prop("WorldId", "Struct", u32(42) * 4, ("Guid", "/Script/CoreUObject"))
            + prop("Recipe", "Struct", recipe, ("IslandRecipe", "/Script/UnwrittenLands"))
            + prop("TerrainDigest", "UInt32", u32(300))
            + prop("Region", "Name", name("L_Windward"))
            + prop("AuthoredRevision", "Int", u32(1)) + name("None") + u32(0))


def check(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def run(exe, root, legacy, foundry):
    origin = legacy.read_bytes() if legacy else synthetic()
    digest = sha256(origin).digest()
    processes = 0

    def step(folder, *args, exit_code=0):
        nonlocal processes
        process = subprocess.Popen([exe, *args], cwd=folder, stdout=subprocess.PIPE, text=True)
        output, _ = process.communicate(timeout=30)
        processes += 1
        check(process.returncode == exit_code, f"{args} exit {process.returncode}, expected {exit_code}")
        return output.strip()

    def setup(label):
        folder = root / label
        folder.mkdir()
        (folder / "legacy.sav").write_bytes(origin)
        return folder

    def snapshot(folder):
        return {p.name: sha256(p.read_bytes()).digest() for p in folder.iterdir() if p.is_file()}

    primary = setup("primary")
    before = snapshot(primary)
    first = step(primary, "legacy")
    check(first == step(primary, "legacy") and before == snapshot(primary), "legacy changed")
    print(first, "twice, SHA-256 unchanged")
    print(step(primary, "controls"))
    step(primary, "prepare")
    prior = step(primary, "read")
    check("generation=1 " in prior, "missing prior generation")
    print(prior)
    step(primary, "install")
    committed = step(primary, "read")
    check("generation=2 " in committed, "missing installed generation")
    print(committed)
    stable = snapshot(primary)
    check(committed == step(primary, "read"), "nonrepeatable load")
    reply = step(primary, "join")
    check(reply == "receipt 780 1004 100 43 2", "missing receipt or unexpected private fields")
    print("PASS host reply", reply)
    check(stable == snapshot(primary), "read or rejoin modified custody")
    for fault, code in (("before", 71), ("after", 72), ("full", 0), ("bad-readback", 0)):
        folder = setup(fault)
        step(folder, "prepare")
        message = step(folder, "install", fault, exit_code=code)
        expected = committed if fault == "after" else prior
        found = step(folder, "read")
        check(expected == found, f"{fault} revealed a mixed generation")
        if fault == "after":
            old = snapshot(folder)
            check(step(folder, "join") == reply, "lost acknowledgement")
            check(old == snapshot(folder), "retry wrote a second result")
        # A leftover temp may still be linked to a published file. Another
        # commit must leave every earlier file intact, even after an abrupt exit.
        kept = snapshot(folder)
        step(folder, "camp" if fault == "after" else "install")
        check(kept.items() <= snapshot(folder).items(), "resumption damaged an older image")
        following = step(folder, "read")
        check(("generation=3 " if fault == "after" else "generation=2 ") in following,
              "stale temporary blocked a later save")
        print(f"PASS {fault} exit={code}", found.split()[0], "resumed", message)
    for case in ("recover", "future", "damaged"):
        folder = setup(case)
        for number in (1, 2):
            slot = f"{number}.published"
            data = bytearray((primary / slot).read_bytes())
            if case == "future" and number == 2:
                data[4] = 99
            elif number == 2 or case == "damaged":
                data[-6] ^= 1
            (folder / slot).write_bytes(data)
        old = snapshot(folder)
        result = step(folder, case)
        check(old == snapshot(folder), "recovery wrote over a source")
        if case == "recover":
            check(result.endswith(prior), "wrong fallback")
            step(folder, "restore")
            check(old.items() <= snapshot(folder).items(), "restore replaced a source")
            check(step(folder, "restored") == "restored=3 source=1 loose=3 installed=0",
                  "confirmed restore did not survive a restart")
        print(f"PASS {case}", result.splitlines()[0])
    print(step(primary, "camp-controls"))
    step(primary, "camp")
    start = step(primary, "read")
    check("generation=3 " in start and "logs=9 rack=1 worked_s=0" in start, "wrong camp")
    print(start)
    for fault, code in (("before", 71), ("after", 72)):
        folder = setup("outing-" + fault)
        for n in (1, 2, 3):
            slot = f"{n}.published"
            (folder / slot).write_bytes((primary / slot).read_bytes())
        step(folder, "away", fault, exit_code=code)
        read = step(folder, "read")
        if fault == "before":
            check(read == start, "worked before publication")
        else:
            check("generation=4 " in read and "logs=3 rack=7 worked_s=5400" in read, "work lost")
            old = snapshot(folder)
            check(step(folder, "join") == reply and step(folder, "read") == read,
                  "rejoin lost the completed job")
            check(old == snapshot(folder), "catch-up repeated")
        print(f"PASS outing {fault} exit={code}", read.splitlines()[0])
    step(primary, "away")
    check(step(primary, "read") == read, "cold trip differs from the committed unacknowledged trip")
    check((primary / "4.published").read_bytes() == (folder / "4.published").read_bytes(),
          "trip changed serialized identity")
    print("camp bytes", (primary / "4.published").stat().st_size)
    rack = setup("rack")
    if foundry:
        for case in ("write", "read"):
            result = subprocess.run([foundry, case], cwd=rack, check=True, capture_output=True,
                                    text=True, timeout=30)
            print("owner probe", result.stdout.strip().splitlines()[-1])
    step(rack, "rack-write")
    sealed = snapshot(rack)
    receipt = step(rack, "rack-read")
    check(sealed == snapshot(rack), "stock read wrote to disk")
    if foundry:
        check("seven records byte-identical" in receipt, "owner records missing")
    print(receipt)
    for saved in root.glob("*/legacy.sav"):
        check(sha256(saved.read_bytes()).digest() == digest, "fixture source changed")
    if legacy:
        check(sha256(legacy.read_bytes()).digest() == digest, "legacy source changed")
    print(f"PASS {processes} child processes, {len(origin)} legacy bytes, "
          f"{(primary / '2.published').stat().st_size} installed bytes")


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("exe", type=Path)
    cli.add_argument("--legacy", type=Path)
    cli.add_argument("--scratch", type=Path)
    cli.add_argument("--foundry", type=Path, help="optional trusted portable Beam executable")
    args = cli.parse_args()
    if args.legacy:
        check(0 < args.legacy.stat().st_size <= 65536, "invalid slot length")
    with tempfile.TemporaryDirectory(dir=args.scratch, prefix="continuum-") as temp:
        run(args.exe.resolve(strict=True), Path(temp), args.legacy,
            args.foundry.resolve(strict=True) if args.foundry else None)
