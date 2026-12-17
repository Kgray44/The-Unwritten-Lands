"""Run from an x64 MSVC developer prompt. Stages pinned math headers in a private temporary directory."""
import argparse
from hashlib import sha256
from pathlib import Path
import subprocess
import tempfile

from . import Trial as t

BEFORE = "cac59cef77def3fa1931961e137bce5a9bf4127d"
AFTER = "07444595d0def9d441040e4679dbcf886512a801"
INTEGRATED = "44029faa03bd4a4e996c82a98852f9b9d278049d"


def prior(source, prepared=False):
    # Both immutable snapshots share every dependency. Give the old declarations
    # a separate namespace to keep the two definitions out of the same scope.
    pins = t.GRAVEL if prepared else t.SHELVES
    if sha256(source).hexdigest() != pins["CoastRill.h"]:
        raise ValueError("Unknown reference declaration")
    return source.replace(b"namespace Coast\n{", b"namespace PriorCoast\n{\nusing namespace Coast;", 1)


def stage(folder, prepared=False):
    # A bounded integration rehearsal may run under a subdirectory of the
    # source checkout. Resolve tree pathspecs relative to the Git root.
    top = subprocess.check_output(["git", "rev-parse", "--show-toplevel"], cwd=t.ROOT).decode().strip()

    def git(*args):
        return subprocess.check_output(["git", *args], cwd=top)

    prefix = t.SOURCE.as_posix()+"/"
    name = prefix+"CoastRill.h"
    before, after = (AFTER, INTEGRATED) if prepared else (BEFORE, AFTER)
    changes = git("diff", "--name-only", before, after, "--", prefix).decode().splitlines()
    expected = [name, prefix+t.CREEK, prefix+t.TERMS] if prepared else [name]
    if changes != expected:
        raise ValueError("Review dependencies before comparing the two versions")
    paths = [prefix+"Coast*.h", prefix+"Performance/Ground/BedLayout.h"]
    if prepared:
        paths.append(prefix+t.TERMS)
    total = 0
    for line in git("ls-tree", "-r", "-l", after, "--", prefix).decode().splitlines():
        info, path = line.split("\t")
        if not (Path(path).match(paths[0]) or path in paths[1:]):
            continue
        mode, kind, key, size = info.split()
        total += int(size)
        if mode != "100644" or kind != "blob" or ".." in Path(path).parts or total > 1 << 20:
            raise ValueError("Unexpected source tree")
        dest = folder/Path(path).relative_to(t.SOURCE)
        dest.parent.mkdir(exist_ok=True, parents=True)
        data = git("cat-file", "blob", key)
        pins = t.PREPARED if prepared else t.GRAVEL
        if path == name and sha256(data).hexdigest() != pins["CoastRill.h"]:
            raise ValueError("Unknown river implementation")
        if path == prefix+t.TERMS and sha256(data).hexdigest() != t.TERMS_HASH:
            raise ValueError("Unknown segment implementation")
        dest.write_bytes(data)
    (folder/"PriorCoast.h").write_bytes(prior(git("show", before+":"+name), prepared))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prepared", action="store_true", help="Compare the 053 prepared course to 052")
    prepared = parser.parse_args().prepared
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        stage(root, prepared)
        switches = ["/DRUNOFF_PREPARED"] if prepared else []
        replay = Path(__file__).resolve().with_name("Replay.cpp")
        subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/O2", "/fp:precise", "/W4", "/WX", "/EHsc",
                        "/DRUNOFF_COMPARE_BANKS", *switches, "/I"+str(root), "/I"+str(t.ROOT/t.SOURCE), str(replay)],
                       cwd=root, check=True, timeout=60)
        subprocess.run([str(root/"Replay.exe")], cwd=root, check=True, timeout=60)


if __name__ == "__main__":
    main()
