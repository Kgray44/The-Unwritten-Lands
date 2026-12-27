"""Freeze explicitly reviewed submissions, one local commit per contribution."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess as sp
import tempfile
import uuid

from Foundry import REPO, ROOT, SHA, delta, git, origin, write

HERE = Path(__file__).resolve().parents[1]
ID = re.compile("[0-9a-f]{32}")


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def entries(path, rev):
    items = git("ls-tree", "-rz", rev, cwd=path).rstrip("\0")
    return dict(item.split("\t", 1)[::-1] for item in items.split("\0") if item)


def integrate(repo, tip, row, accepted, profile, assets):
    path = Path(row["source"])
    origin(path)
    base, head = row["base"], row["commit"]
    files = delta(path, base, head)
    require(files == row["files"] and len(files) <= 128, "check file list or split contribution")
    require(set(row["depends"]) <= accepted.keys(), "missing or blocked dependency")
    require(set(row["assets"]) <= assets, "asset admission required")
    require(row["profile"] == profile or all(x.startswith("docs/") for x in files),
            "different startup profile")
    require(not git("rev-list", "--merges", f"{base}..{head}", cwd=path),
            "submit a focused linear change")
    require(int(git("rev-list", "--count", f"{base}..{head}", cwd=path)) <= 32,
            "split long history")
    if not any(accepted[k]["commit"] == base for k in row["depends"]):
        git("merge-base", "--is-ancestor", base, tip, cwd=repo)
    previous, current, proposed = entries(path, base), entries(repo, tip), entries(path, head)
    total = 0
    with tempfile.TemporaryDirectory() as scratch:
        env = dict(os.environ, GIT_INDEX_FILE=str(Path(scratch)/"index"))

        def index(*args, data=None):
            return sp.check_output(["git", "--no-lazy-fetch", *args], cwd=repo,
                                   input=data, env=env).decode().strip()

        index("read-tree", tip)
        edits = bytearray()
        for name in files:
            require(previous.get(name) == current.get(name), "base mismatch: "+name)
            for key, other in accepted.items():
                require(key in row["depends"] or name not in other["files"],
                        "shared ownership: "+name)
            meta = proposed.get(name)
            require(name.lower().endswith((".cpp", ".h", ".hpp", ".cs", ".py", ".md",
                                           ".json", ".ini", ".usf", ".ush", ".txt")),
                    "separate asset or file review: "+name)
            if meta:
                mode, kind, oid = meta.split()
                require(kind == "blob" and mode in ("100644", "100755"), "non-file")
                total += int(git("cat-file", "-s", oid, cwd=path))
                require(total <= 16 << 20, "split large contribution")
                blob = sp.check_output(["git", "--no-lazy-fetch", "cat-file", "blob", oid], cwd=path)
                require(b"\0" not in blob and not blob.startswith(b"version https://git-lfs"),
                        "binary content")
                require(index("hash-object", "-w", "--stdin", data=blob) == oid, "blob mismatch")
            else:
                mode, oid = "0", "0"*40
            edits.extend(f"{mode} {oid}\t{name}\0".encode())
        index("update-index", "-z", "--index-info", data=edits)
        tree = index("write-tree")
        after = entries(repo, tree)
        require(len({k.casefold() for k in after}) == len(after), "case collision")
        require(all(after.get(k) == proposed.get(k) for k in files)
                and {k for k in current.keys() | after.keys() if current.get(k) != after.get(k)}
                == set(files), "unexpected tree changes")
        return index("commit-tree", tree, "-p", tip, "-m",
                     f"Foundry {row['id']} from {head}")


def freeze(baseline, pins, profile, assets, repo=HERE, root=ROOT):
    origin(repo)
    require(SHA.fullmatch(baseline) and git("rev-parse", baseline+"^{commit}", cwd=repo)
            == baseline, "supply exact known-good baseline")
    batch = uuid.uuid4().hex
    folder = root/"Active"/batch
    folder.mkdir()
    tip = baseline
    accepted = {}
    for pin in pins:
        key, _, sha = pin.partition(":")
        require(ID.fullmatch(key) and SHA.fullmatch(sha), "use id:fullSHA")
    for pin in pins:
        key, _, sha = pin.partition(":")
        file = folder/(key+".json")
        try:
            (root/"Pending"/file.name).rename(file)
        except FileNotFoundError:
            print(key, "not pending")
            continue
        try:
            require(file.stat().st_size <= 65536, "oversize")
            row = json.loads(file.read_bytes())
            require(row["repository"] == REPO and row["id"] == key and row["commit"] == sha
                    and row["sample"] is False and row["status"] == "pending", "invalid pin or sample")
            require(not any(r["commit"] == sha for r in accepted.values()), "duplicate revision")
            new = integrate(repo, tip, row, accepted, profile, assets)
        except (ValueError, KeyError, TypeError, OSError, sp.CalledProcessError) as error:
            file.rename(root/"Blocked"/file.name)
            write(root/"Blocked"/(key+".reason.json"),
                  dict(id=key, status="blocked", reason=str(error), batch=batch))
            print(key, "blocked", error)
            continue
        row.update(status="active", batch=batch, rollbackCommit=new)
        write(file, row)
        accepted[key] = row
        tip = new
    if not accepted:
        folder.rmdir()
        raise ValueError("No compatible contributions")
    git("update-ref", "refs/foundry/"+batch, tip, "0"*40, cwd=repo)
    manifest = dict(batch=batch, baseline=baseline, combined=tip, profile=profile,
                    ids=list(accepted), status="frozen")
    write(folder/"batch.json", manifest)
    print(folder, tip)
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline")
    parser.add_argument("pins", nargs="+", help="reviewed ID:SHA, dependencies first")
    parser.add_argument("--profile", default="default")
    parser.add_argument("--asset", action="append", default=[])
    args = parser.parse_args()
    from UnrealLease import reserve
    require(len(args.pins) <= 12, "split batch")
    reserve(128 << 20, 512 << 20)
    freeze(args.baseline, args.pins, args.profile, set(args.asset))
