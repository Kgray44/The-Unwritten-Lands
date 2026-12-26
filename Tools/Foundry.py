"""Local contribution intake. No worker, merge, build or publication."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess as sp
import uuid

ROOT = Path(r"D:\UnwrittenLands\Coordination\Integration")
REPO = "Kgray44/The-Unwritten-Lands"
SHA = re.compile("[a-f0-9]{40}")
FIELDS = ("project", "description", "checks", "expected", "route", "rollback",
          "profile", "compatibility")
LISTS = ("depends", "assets", "tests")


def git(*args, cwd=None):
    return sp.check_output(["git", "--no-lazy-fetch", *args], cwd=cwd,
                           encoding="utf-8").strip()


def origin(path):
    url = git("remote", "get-url", "origin", cwd=path).removesuffix(".git")
    if url.lower() not in (f"https://github.com/{REPO}".lower(),
                            f"git@github.com:{REPO}".lower()):
        raise ValueError("Use a checkout of " + REPO)


def delta(path, base, head):
    if not all(SHA.fullmatch(x) for x in (base, head)):
        raise ValueError("Full commit SHAs required")
    git("merge-base", "--is-ancestor", base, head, cwd=path)
    files = git("diff", "--no-renames", "--name-only", "-z", base, head, cwd=path)
    if not files:
        raise ValueError("Empty contribution")
    return files.rstrip("\0").split("\0")


def write(path, record):
    data = json.dumps(record, indent=2, ensure_ascii=False).encode()
    if len(data) > 65536:
        raise ValueError("Keep each record under 64 KiB")
    tmp = path.with_suffix("." + uuid.uuid4().hex + ".tmp")
    with tmp.open("xb") as f:
        f.write(data)
        f.flush()
        os.fsync(f.fileno())
    os.replace(tmp, path)


def submit(a, root=ROOT):
    path = Path(git("rev-parse", "--show-toplevel"))
    origin(path)
    base, head = [git("rev-parse", "--verify", "--end-of-options", rev+"^{commit}")
                  for rev in (a.base, a.head)]
    record = {k: getattr(a, k) for k in FIELDS + LISTS}
    if any(not record[k].strip() for k in FIELDS) or not a.tests:
        raise ValueError("Supply every field. Use --tests none for docs")
    record.update(id=uuid.uuid4().hex, repository=REPO, source=str(path),
                  base=base, commit=head, files=delta(path, base, head),
                  status="sample" if a.sample else "pending", sample=a.sample)
    for folder in ("Pending", "Active", "Results", "Blocked", "Archive"):
        (root / folder).mkdir(parents=True, exist_ok=True)
    target = root / ("Archive" if a.sample else "Pending") / (record["id"]+".json")
    write(target, record)
    print(target)
    return target


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    commands = cli.add_subparsers(required=True)
    new = commands.add_parser("submit")
    new.add_argument("--base", required=True, help="exclusive parent of the contribution")
    new.add_argument("--head", default="HEAD")
    for key in FIELDS:
        new.add_argument("--"+key, required=True)
    for key in LISTS:
        new.add_argument("--"+key, action="append", default=[])
    new.add_argument("--sample", action="store_true", help="archived only")
    new.set_defaults(run=submit)
    args = cli.parse_args()
    if os.name == "nt":
        from UnrealLease import reserve
        reserve(8 << 20, 1 << 20)
    args.run(args)


if __name__ == "__main__":
    main()
