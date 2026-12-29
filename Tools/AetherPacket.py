"""Build or recheck the private, offline PR 203 review packet. No live services."""
import argparse
from contextlib import contextmanager
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
BASE = "35fca37187338a94d7e1e3136ba2f9dc2989d015"
PRIOR = "d3797bd63f71964a977e97e755218abf4e380c43"
PAYLOAD = "22f17168ea5541c2c5af6190d6dfd8e06ec49c39"
CONTRACT = "Tests/Aether/CoreContract.json"
PARTS = ("01-ordinary", "02-developer", "03-portable", "04-records")


def require(condition, message):
    if not condition:
        raise ValueError(message)


def git(*args, env=None, data=None):
    # Refuse lazy blob retrieval in partial clones. Asset pins are tree metadata.
    base = dict(os.environ, GIT_NO_LAZY_FETCH="1", GIT_TERMINAL_PROMPT="0", GIT_NO_REPLACE_OBJECTS="1")
    return subprocess.run(["git", "-c", "core.hooksPath=/dev/null", *args], cwd=ROOT, input=data,
                          env={**base, **(env or {})}, stdout=subprocess.PIPE, check=True).stdout


def oid(ref):
    return git("rev-parse", "--verify", ref).decode().strip()


def classify(path, rules):
    matches = [key for key, paths in rules.items() if path in paths]
    require(len(matches) == 1, "Unclassified or overlapping path " + path)
    role = matches[0]
    stage = role.split("/")[0]
    require(stage in PARTS and re.fullmatch(r"[A-Za-z0-9_./-]+", path) and ".." not in path,
            "Bad role or path " + path)
    root, ext = path.split("/")[0], Path(path).suffix
    require(ext in {"Source": {".cpp", ".h", ".inl"}, "Tests": {".cpp", ".h", ".py", ".txt", ".json"},
                    "Tools": {".py"}, "docs": {".md"}}.get(root, set()), "No asset or binary changes")
    return stage, role.split("/")[1]


def check_delta(head, rules):
    delta = {}
    for line in git("diff", "--raw", "--no-abbrev", "--no-renames", BASE, head).decode().splitlines():
        info, path = line.split("\t")
        prior, mode, old, new, status = info[1:].split()
        require(status in ("A", "M") and mode in ("100644", "100755") and
                prior in ("000000", mode), "Unexpected deletion, mode or link " + path)
        stage, role = classify(path, rules)
        delta[path] = dict(part=stage, role=role, before=old if status=="M" else None, after=new, mode=mode)
    require(set(delta) == {p for paths in rules.values() for p in paths}, "Missing classified path")
    return delta


def preflight(candidate, files):
    require(re.fullmatch("[a-f0-9]{40}", candidate) and oid(candidate+"^{commit}")==candidate,
            "Full candidate commit required")
    manifest = json.loads(files["manifest.json"])
    runtime = {p: row for p,row in manifest["changes"].items() if row["part"]==PARTS[0]}
    inputs = set(runtime) | set(manifest["inputs"])
    touched = git("diff", "--no-renames", "--name-only", BASE, candidate).decode().splitlines()
    conflicts = sorted(inputs.intersection(touched))
    require(not conflicts, "Core review needed for changed preimages: " + ", ".join(conflicts))
    with isolated_index(candidate) as env:
        git("apply", "--cached", "--check", "-", env=env, data=files[PARTS[0]+".patch"])
    return [p for p in touched if p.startswith(("Source/", "Config/", "Plugins/", "Content/"))]


@contextmanager
def isolated_index(base):
    # No checkout and no writes to the real index or object store.
    with tempfile.TemporaryDirectory() as scratch:
        objects = Path(scratch)/"objects"
        objects.mkdir()
        real = git("rev-parse", "--path-format=absolute", "--git-path", "objects").decode().strip()
        env = dict(GIT_INDEX_FILE=str(Path(scratch)/"index"), GIT_OBJECT_DIRECTORY=str(objects),
                   GIT_ALTERNATE_OBJECT_DIRECTORIES=real)

        git("read-tree", base, env=env)
        yield env


def replay(parts, head, delta):
    with isolated_index(BASE) as env:
        def tree():
            return git("write-tree", "--missing-ok", env=env).decode().strip()

        def apply(patch, reverse=False):
            direction = ["--reverse"] if reverse else []
            git("apply", "--cached", "--whitespace=error", *direction, "-", env=env, data=patch)

        trees = [tree()]
        require(trees[0] == oid(BASE+"^{tree}"), "Base mismatch")
        for name in PARTS:
            apply(parts[name+".patch"])
            trees.append(tree())
            actual = git("diff-index", "--cached", "--name-only", BASE, env=env).decode().splitlines()
            wanted = {p for p, row in delta.items() if row["part"] <= name}
            require(set(actual)==wanted, "Patch boundary drift " + name)
        require(trees[-1] == oid(head+"^{tree}"), "Head mismatch")
        for i in reversed(range(len(PARTS))):
            apply(parts[PARTS[i]+".patch"], True)
            require(tree()==trees[i], "Rollback mismatch " + PARTS[i])
        return trees


def encode(value):
    return (json.dumps(value, indent=2, ensure_ascii=False)+"\n").encode()


def packet(head):
    require(re.fullmatch("[a-f0-9]{40}", head) and head==oid("HEAD"), "Use exact checked out head")
    git("diff", "--exit-code", "--quiet", head, "--", "Tools/AetherPacket.py", CONTRACT, "Tests/Aether/CorePacket.py")
    for parent, child in ((BASE, PRIOR), (PRIOR, PAYLOAD), (PAYLOAD, head)):
        git("merge-base", "--is-ancestor", parent, child)
    git("diff", "--exit-code", PAYLOAD, head, "--", "Source", "Tools/Aether.py", "Tests/Aether/ReturnGuard.cpp")
    git("diff", "--check", BASE, head)
    contract = json.loads(git("show", head+":"+CONTRACT))
    require(contract["ready"] is False and not contract["vendor_files"] and
            all(c["status"] in ("NOT RUN","BLOCKED") for c in contract["cases"]), "Unexpected native admission")
    delta = check_delta(head, contract.pop("paths"))
    pins = {p: oid(head+":"+p) for p in contract["baseline_files"]}
    require(all(oid(BASE+":"+p)==blob for p,blob in pins.items()), "Base inputs changed")
    parts = {}
    for part in PARTS:
        paths = [p for p,d in delta.items() if d["part"]==part]
        patch = git("diff", "--no-ext-diff", "--no-textconv", "--no-renames", "--full-index",
                    "--src-prefix=a/", "--dst-prefix=b/", BASE, head, "--", *paths)
        require(patch and b"\0" not in patch and b"\nBinary files " not in patch, "Non-text or empty part")
        patch.decode("utf-8")
        parts[part+".patch"] = patch
    trees = replay(parts, head, delta)
    contract.update(base=BASE, prior=PRIOR, payload=PAYLOAD, head=head, inputs=pins, changes=delta,
                    id="offline-aether-203-"+head[:12], trees=trees,
                    sha256={p: hashlib.sha256(data).hexdigest() for p,data in parts.items()})
    return {**parts,"manifest.json":encode(contract)}


def verify(directory, files):
    require(not directory.is_symlink() and {p.name for p in directory.iterdir()}==set(files), "Packet members differ")
    for name, expected in files.items():
        path = directory/name
        require(not path.is_symlink() and path.is_file() and path.read_bytes()==expected, "Changed member " + name)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--head", required=True)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--out", type=Path)
    group.add_argument("--check", type=Path)
    parser.add_argument("--onto", help="Dry-run ordinary patch against a local Core SHA without checkout")
    args = parser.parse_args()
    files = packet(args.head)
    if args.onto:
        drift = preflight(args.onto, files)
        print("Ordinary patch applies. Requalify other changed inputs:", len(drift))
        for path in drift:
            print(path)
    if args.out:
        dest = args.out.resolve()
        require(not dest.is_relative_to(ROOT), "Keep packet outside checkout")
        dest.mkdir(mode=0o700)
        for name, content in files.items():
            with (dest/name).open("xb") as out:
                out.write(content)
    verify(args.out or args.check, files)
    print("PASS source replay and rollback", args.head, "ready=false")


if __name__ == "__main__":
    main()
