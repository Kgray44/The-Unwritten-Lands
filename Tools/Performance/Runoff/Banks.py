"""Run from an x64 MSVC developer prompt. Stages pinned math headers in a private temporary directory."""
from hashlib import sha256
from pathlib import Path
import subprocess
import tempfile

from . import Trial as t

BEFORE = "cac59cef77def3fa1931961e137bce5a9bf4127d"
AFTER = "07444595d0def9d441040e4679dbcf886512a801"


def prior(source):
    # Both immutable snapshots share every dependency. Give the old declarations
    # a separate namespace to keep the two definitions out of the same scope.
    if sha256(source).hexdigest() != t.SHELVES["CoastRill.h"]:
        raise ValueError("Unknown reference declaration")
    return source.replace(b"namespace Coast\n{", b"namespace Reference051\n{\nusing namespace Coast;", 1)


def stage(folder):
    # A bounded integration rehearsal may run under a subdirectory of the
    # source checkout. Resolve tree pathspecs relative to the Git root.
    top = subprocess.check_output(["git", "rev-parse", "--show-toplevel"], cwd=t.ROOT).decode().strip()

    def git(*args):
        return subprocess.check_output(["git", *args], cwd=top)

    prefix = t.SOURCE.as_posix()+"/"
    name = prefix+"CoastRill.h"
    changes = git("diff", "--name-only", BEFORE, AFTER, "--", prefix).decode().splitlines()
    if changes != [name]:
        raise ValueError("Review dependencies before comparing the two versions")
    paths = [prefix+"Coast*.h", prefix+"Performance/Ground/BedLayout.h"]
    total = 0
    for line in git("ls-tree", "-r", "-l", AFTER, "--", prefix).decode().splitlines():
        info, path = line.split("\t")
        if not (Path(path).match(paths[0]) or path == paths[1]):
            continue
        mode, kind, key, size = info.split()
        total += int(size)
        if mode != "100644" or kind != "blob" or ".." in Path(path).parts or total > 1 << 20:
            raise ValueError("Unexpected source tree")
        dest = folder/Path(path).relative_to(t.SOURCE)
        dest.parent.mkdir(exist_ok=True, parents=True)
        data = git("cat-file", "blob", key)
        if path == name and sha256(data).hexdigest() != t.GRAVEL["CoastRill.h"]:
            raise ValueError("Unknown gravel implementation")
        dest.write_bytes(data)
    (folder/"Reference051.h").write_bytes(prior(git("show", BEFORE+":"+name)))


def main():
    with tempfile.TemporaryDirectory() as directory:
        root = Path(directory)
        stage(root)
        replay = Path(__file__).resolve().with_name("Replay.cpp")
        subprocess.run(["cl.exe", "/nologo", "/std:c++20", "/O2", "/fp:precise", "/W4", "/WX", "/EHsc",
                        "/DRUNOFF_COMPARE_BANKS", "/I"+str(root), "/I"+str(t.ROOT/t.SOURCE), str(replay)],
                       cwd=root, check=True, timeout=60)
        subprocess.run([str(root/"Replay.exe")], cwd=root, check=True, timeout=60)


if __name__ == "__main__":
    main()
