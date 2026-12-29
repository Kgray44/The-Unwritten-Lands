"""Exercise only the ordinary patch against the pinned base in a private temporary index."""
import argparse
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
root = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(root/"Tools"))
import AetherPacket as packet


def refused(function, *args):
    try:
        function(*args)
    except ValueError:
        return
    raise AssertionError("unexpected admission")


def smoke(files, temp, base, expected_tree, retain):
    cc = shutil.which("g++") or shutil.which("clang++")
    if not cc:
        raise SystemExit("A C++20 compiler is required.")
    flags = [cc, "-std=c++20", "-DTUL_PORTABLE_HYDROLOGY=1", "-Wall", "-Wextra", "-Werror"]
    src = Path("Source/UnwrittenLands")
    control = ["ReturnGuard", "Nightwatch", "Reach"]
    unit = src/"Aether/FirstLight.cpp"
    tests = [Path("Tests/Aether")/(name+".cpp") for name in control]
    # Ask the real compiler for the dependency closure. Materialize source
    # from the patched index only. The three external drivers come from HEAD.
    deps = subprocess.check_output([*flags, "-I", src, "-MM", unit, *tests], cwd=root, text=True)
    paths = {(root/name).resolve().relative_to(root) for name in deps.split()
             if not name.endswith(":") and name!=chr(92)}
    with packet.isolated_index(base) as env:
        packet.git("apply", "--cached", "-", data=files["01-ordinary.patch"], env=env)
        assert packet.git("write-tree","--missing-ok",env=env).decode().strip()==expected_tree
        for path in sorted(paths):
            target = temp/path
            target.parent.mkdir(parents=True, exist_ok=True)
            if path in tests:
                target.write_bytes(packet.git("show", "HEAD:"+str(path)))
            else:
                assert path.is_relative_to(src) and path.suffix in (".h",".inl",".cpp")
                target.write_bytes(packet.git("show", ":"+str(path), env=env))
        packet.git("apply", "--cached", "--reverse", "-", data=files["01-ordinary.patch"], env=env)
        assert packet.git("write-tree","--missing-ok",env=env).decode().strip()==packet.oid(base+"^{tree}")
    if retain:
        # Run the bare owner include without any Aether include or object.
        # Fail closed if this test would silently substitute a missing file.
        rill = src/"CoastRill.h"
        assert str(rill) in retain
        probe = [*flags, "-I", temp/src, "-x", "c++", "-fsyntax-only", "-"]
        reference = '#include "CoastRill.h"\n'
        raw = subprocess.run(probe, input=reference, text=True, capture_output=True)
        if raw.returncode:
            print("FAIL unmodified owner include",raw.stderr[:550])
        else:
            print("Bare header accepted by this compiler, owner drift still held")
        restored = []
        for name in retain:
            path = Path(name)
            assert path in paths and path.is_relative_to(src) and path.suffix==".h"
            if path!=rill and path!=src/"Quartermaster/FieldStack.h":
                continue
            restored.append(name)
            original = packet.git("show",packet.BASE+":"+name)
            if path==rill:
                assert (temp/path).read_bytes().replace(
                    b"rows,RockStrike* strike=nullptr) const", b"rows,RockStrike* strike) const")==original
            (temp/path).write_bytes(original)
        subprocess.run(probe, input=reference, text=True, check=True)
        print("STUDY ONLY with base portable inputs retained", *restored)
    flags += ["-I", temp/src]
    model = temp/"model.o"
    subprocess.run([*flags, "-c", temp/unit, "-o", model], check=True)
    for name, path in zip(control, tests):
        exe = temp/name
        subprocess.run([*flags, temp/path, model, "-o", exe], check=True)
        for phase in (["write", temp/"slot"], ["read", temp/"slot"], []):
            subprocess.run([exe, *phase], check=True)
    print("PASS isolated ordinary portable dependencies", len(paths)-len(tests), "three cold pairs")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--review", choices=["170","181"], help="Pinned source study only, never owner admission")
    args = parser.parse_args()
    head = packet.oid("HEAD")
    files = packet.packet(head)
    manifest = json.loads(files["manifest.json"])
    assert manifest["head"]==head and not manifest["ready"]
    assert not packet.preflight(packet.BASE, files)
    refused(packet.preflight, packet.PRIOR, files)
    refused(packet.classify, "Content/Vendor.uasset", {"01-ordinary/asset":["Content/Vendor.uasset"]})
    refused(packet.classify, "Source/X.h", {})
    refused(packet.classify, "Source/X.h", {"01-ordinary/a":["Source/X.h"], "03-portable/b":["Source/X.h"]})
    with tempfile.TemporaryDirectory() as scratch:
        temp = Path(scratch)
        for name, body in files.items():
            (temp/name).write_bytes(body)
        packet.verify(temp, files)
        for name, body in files.items():
            (temp/name).write_bytes(body[:-1])
            refused(packet.verify, temp, files)
            (temp/name).write_bytes(body)
        (temp/"extra").touch()
        refused(packet.verify, temp, files)
        base, tree = packet.BASE, manifest["trees"][1]
        retain = []
        if args.review:
            stamp = manifest["review_only"][args.review]
            base, tree = stamp["commit"], stamp["ordinary_tree"]
            retain = stamp["portable_drift"]
            if stamp["holds"]:
                try:
                    packet.preflight(base, files)
                except ValueError as error:
                    assert all(path in str(error) for path in stamp["holds"])
                    print("HELD", error)
                else:
                    raise AssertionError("Pinned owner changes must block admission")
            else:
                print("Other candidate changes to review", len(packet.preflight(base,files)))
            print("REVIEW ONLY", base, tree)
        smoke(files, temp, base, tree, retain)
    print("PASS preimage conflicts, duplicate classification, unexpected content, truncation and reverse trees")


if __name__ == "__main__":
    main()
