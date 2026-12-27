"""Freeze explicitly reviewed submissions, one local commit per contribution."""
import argparse
import hashlib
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


def freeze(baseline, pins, profile, assets, repo=HERE, root=ROOT, record_hashes=None, scheduler_claim=None):
    origin(repo)
    require(SHA.fullmatch(baseline) and git("rev-parse", baseline+"^{commit}", cwd=repo)
            == baseline, "supply exact known-good baseline")
    for pin in pins:
        key, _, sha = pin.partition(":")
        require(ID.fullmatch(key) and SHA.fullmatch(sha), "use id:fullSHA")
    keys=[pin.split(":",1)[0] for pin in pins]
    require(len(keys)==len(set(keys)),"unique reviewed IDs")
    if record_hashes is not None:
        require(set(record_hashes)==set(keys) and all(re.fullmatch("[a-f0-9]{64}",h) for h in record_hashes.values()),
                "exact reviewed record SHA256 for every ID")
    require(scheduler_claim is None or ID.fullmatch(scheduler_claim) and record_hashes is not None, "scheduler claim requires reviewed hashes")
    batch = uuid.uuid4().hex
    folder = root/"Active"/batch
    folder.mkdir()
    tip = baseline
    accepted = {}
    for pin in pins:
        key, _, sha = pin.partition(":")
        file = folder/(key+".json")
        try:
            (root/"Pending"/file.name).rename(file)
        except FileNotFoundError:
            print(key, "not pending")
            continue
        try:
            require(file.is_file() and not file.is_symlink() and file.resolve()==file.absolute() and file.stat().st_size <= 65536, "oversize or redirected claimed record")
            raw = file.read_bytes()
            if record_hashes is not None:
                require(hashlib.sha256(raw).hexdigest()==record_hashes[key],
                        "claimed pending record changed after review")
            from FoundrySchedulerState import decode_record
            row = decode_record(raw)
            require(row["repository"] == REPO and row["id"] == key and row["commit"] == sha
                    and row["sample"] is False and row["status"] == "pending", "invalid pin or sample")
            require(not any(r["commit"] == sha for r in accepted.values()), "duplicate revision")
            if scheduler_claim is not None:
                import FoundryExactAdmission as E
                import FoundrySchedulerState as state
                policy = E.current(root)
                if policy:
                    expected = policy["pins"]
                    require(keys == [expected["id"]] and baseline == expected["base"]
                            and profile == "default" and not assets, "Exact singleton required")
                    claim = state.load(state.claim_path(root, scheduler_claim))
                    require(claim["id"] == scheduler_claim and claim["state"] == "running"
                            and claim["stage"] == "freeze" and claim["stage_runs"] == 1,
                            "Exact scheduled freeze intent required")
                    E.bound(root, policy, claim)
                    E.validate(root, policy, row, hashlib.sha256(raw).hexdigest())
                else:
                    require(not E.marker(root, key).exists(), "Exact policy missing")
            new = integrate(repo, tip, row, accepted, profile, assets)
            if scheduler_claim is not None and policy:
                require(git("rev-parse", new+"^{tree}", cwd=repo) == expected["tree"],
                        "Exact frozen tree mismatch")
                E.check(root, policy)
        except (ValueError, KeyError, TypeError, OSError, sp.CalledProcessError) as error:
            file.rename(root/"Blocked"/file.name)
            write(root/"Blocked"/(key+".reason.json"),
                  dict(id=key, status="blocked", reason=str(error), batch=batch))
            print(key, "blocked", error)
            continue
        row.update(status="active", batch=batch, rollbackCommit=new)
        if scheduler_claim is not None:row["reviewedRecordSha256"]=record_hashes[key]
        write(file, row)
        accepted[key] = row
        tip = new
    if not accepted:
        folder.rmdir()
        raise ValueError("No compatible contributions")
    git("update-ref", "refs/foundry/"+batch, tip, "0"*40, cwd=repo)
    manifest = dict(batch=batch, baseline=baseline, combined=tip, profile=profile,
                    ids=list(accepted), status="frozen")
    if scheduler_claim is not None:
        manifest.update(scheduler_claim=scheduler_claim,active_record_sha256={k:hashlib.sha256((folder/(k+".json")).read_bytes()).hexdigest() for k in accepted})
    write(folder/"batch.json", manifest)
    print(folder, tip)
    return manifest


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("baseline")
    parser.add_argument("pins", nargs="+", help="reviewed ID:SHA, dependencies first")
    parser.add_argument("--profile", default="default")
    parser.add_argument("--asset", action="append", default=[])
    parser.add_argument("--record-sha", action="append", help="reviewed ID:SHA256 of exact pending JSON")
    parser.add_argument("--scheduler-claim", help="exact existing scheduler claim identity; omitted for Core manual freeze")
    args = parser.parse_args()
    from UnrealLease import reserve
    require(len(args.pins) <= 12, "split batch")
    reserve(128 << 20, 512 << 20)
    hashes=None
    if args.record_sha is not None:
        pairs=[x.split(":",1) for x in args.record_sha]
        require(all(len(x)==2 for x in pairs) and len({x[0] for x in pairs})==len(pairs),"unique ID:SHA256")
        hashes=dict(pairs)
    freeze(args.baseline, args.pins, args.profile, set(args.asset), record_hashes=hashes, scheduler_claim=args.scheduler_claim)
