"""Core-only, one-use AUTO admission for a reviewed ordinary source delta.

Review an offline Foundry submission before it enters Pending. Arm only while
paused, using the digest reviewed independently by the operator. The trust
boundary is the same Core-owned local scheduler directory as the registry.
"""

import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import uuid

import Foundry as F
import FoundryAutoAdmission as A
import FoundrySchedulerState as S
from FoundrySchedulerState import require


def path(root):
    return S.directory(root) / "ExactAdmission.json"


def marker(root, key):
    require(S.ID.fullmatch(key), "Invalid one-use ID")
    return S.directory(root) / "ExactReservations" / (key + ".json")


def bounded(p):
    require(
        p.is_file()
        and not p.is_symlink()
        and p.resolve() == p.absolute()
        and 0 < p.stat().st_size <= S.MAX_RECORD,
        "Expected a regular bounded file",
    )
    raw = p.read_bytes()
    require(0 < len(raw) <= S.MAX_RECORD, "Record size changed")
    return S.decode_record(raw), hashlib.sha256(raw).hexdigest()


def current(root):
    p = path(root)
    if not p.exists() and not p.is_symlink():
        return None
    state = S.load(p)
    require(
        type(state) is dict
        and state["version"] == 1
        and type(state["armed"]) is bool
        and S.semantic_digest(state["pins"]) == state["approval"],
        "Invalid exact policy",
    )
    return state if state["armed"] else None


def registry(root, routine_id):
    reg, raw = bounded(S.directory(root) / "Registry.json")
    routine = S.valid_routine(reg["routines"][routine_id])
    require(
        reg["version"] == 1
        and routine["enabled"]
        and routine["max_batch"] == 1
        and len(routine["cases"]) == 1
        and not routine["assets"]
        and not any(r["enabled"] for k, r in reg["routines"].items() if k != routine_id),
        "One enabled singleton routine required",
    )
    require(
        not any(p["enabled"] for p in A.policies(root)["policies"].values()),
        "Disable standing policies first",
    )
    return dict(routine=routine, raw=raw, semantic=S.semantic_digest(reg))


def describe(root, row, raw, checkout, routine_id):
    # Never choose the repository from an untrusted field.
    require(
        row["source"] == str(checkout)
        and row["repository"] == F.REPO
        and S.ID.fullmatch(row["id"])
        and row["sample"] is False
        and row["status"] == "pending",
        "Invalid offline identity",
    )
    reg = registry(root, routine_id)
    routine = reg["routine"]
    require(
        row["base"] == routine["baseline"]
        and S.SHA.fullmatch(row["commit"])
        and not row["depends"]
        and not row["assets"]
        and row["tests"] == routine["cases"],
        "One direct contribution and one exact case required",
    )
    files = row["files"]
    require(type(files) is list and 0 < len(files) <= 128, "Exact file list required")
    try:
        A.regular_checkout(checkout)
        origin = A.origin(checkout)
        # exact_source checks Git's full delta against files before file hygiene.
        A.exact_source(
            root,
            row,
            dict(
                source_root=str(checkout),
                project=row["project"],
                origin=origin,
                allowed_prefixes=files,
            ),
            routine,
        )
        parent_tree = F.git("show", "-s", "--format=%P:%T", row["commit"], cwd=checkout)
    except subprocess.CalledProcessError as exc:
        raise ValueError("Unavailable reviewed Git source") from exc
    parent, tree = parent_tree.split(":")
    require(parent == row["base"] and S.SHA.fullmatch(tree), "Single parent required")
    return dict(
        id=row["id"],
        checkout=str(checkout),
        origin=origin,
        project=row["project"],
        base=parent,
        commit=row["commit"],
        tree=tree,
        files=files,
        registry=reg,
        raw=raw,
        semantic=S.semantic_digest(row),
    )


def review(root, record, checkout, routine):
    row, raw = bounded(record)
    pins = describe(root, row, raw, checkout, routine)
    return dict(version=1, armed=True, pins=pins, approval=S.semantic_digest(pins))


def paused(root):
    import FoundryLifecycle as L

    c = S.read_control(root)
    S.validate_control(c)
    require(
        c["mode"] == "paused"
        and c["request"] is None
        and L.read(root)["state"] == "stopped"
        and L.daemon_free(root)
        and L.no_owned_child(root, L.process_state),
        "Pause and stop the managed worker first",
    )


def arm(root, record, checkout, routine, approval):
    with S.mutex(root, "worker", wait=0), S.mutex(root):
        paused(root)
        require(not current(root), "Disarm the prior exact policy first")
        state = review(root, record, checkout, routine)
        require(approval == state["approval"], "Review digest changed")
        key = state["pins"]["id"]
        require(
            not (Path(root) / "Pending" / (key + ".json")).exists()
            and not marker(root, key).exists()
            and not S.grant_path(root, key).exists()
            and all(
                g["status"] not in ("ready", "claimed") for g in S.records(root, "Grants").values()
            )
            and all(
                c["state"] in ("completed", "failed", "held")
                and not c.get("uncertain")
                and key not in c["ids"]
                for c in S.records(root, "Claims").values()
            ),
            "Used ID or competing work",
        )
        S.atomic(path(root), state)
        return state


def disarm(root, approval):
    with S.mutex(root, "worker", wait=0), S.mutex(root):
        paused(root)
        state = current(root)
        require(state and state["approval"] == approval, "Wrong exact policy")
        key = state["pins"]["id"]
        for c in S.records(root, "Claims").values():
            if key in c["ids"]:
                if c["state"] in ("deferred", "ready") and not c["child"] and not c["uncertain"]:
                    c.update(state="held", reason="One-use admission retired by Core")
                    S.atomic(S.claim_path(root, c["id"]), c)
                require(
                    c["state"] in ("completed", "failed", "held")
                    and not c.get("uncertain")
                    and not c.get("child"),
                    "Reconcile active or uncertain claim first",
                )
        g = S.load(S.grant_path(root, key))
        if g and g.get("approval") == approval and g["status"] != "completed":
            g.update(status="held", revision=g["revision"] + 1)
            S.atomic(S.grant_path(root, key), g)
        state["armed"] = False
        S.atomic(path(root), state)
        return state


def check(root, state):
    p = state["pins"]
    ctrl = S.read_control(root)
    require(
        current(root) == state
        and ctrl["mode"] == "auto"
        and ctrl["request"] is None
        and not (Path(root).parent.parent / "gaming-mode.gate").exists(),
        "Exact admission paused or changed",
    )
    require(
        registry(root, p["registry"]["routine"]["id"]) == p["registry"], "Exact registry changed"
    )


def validate(root, state, row, raw):
    p = state["pins"]
    require(raw == p["raw"] and S.semantic_digest(row) == p["semantic"], "Submission changed")
    require(
        describe(root, row, raw, Path(p["checkout"]), p["registry"]["routine"]["id"]) == p,
        "Reviewed source changed",
    )
    check(root, state)


def reserve(root, state, clock):
    """Under scheduler locks, fail closed on partial reservation or grant."""
    check(root, state)
    p = state["pins"]
    key = p["id"]
    claims = S.records(root, "Claims")
    grants = S.records(root, "Grants")
    require(
        all(k == key or g["status"] not in ("ready", "claimed") for k, g in grants.items())
        and all(
            key in c["ids"]
            or (c["state"] in ("completed", "failed", "held") and not c.get("uncertain"))
            for c in claims.values()
        ),
        "Competing work",
    )
    own = [c for c in claims.values() if key in c["ids"]]
    require(len(own) <= 1, "Duplicate exact claims")
    if own:
        if own[0]["state"] == "running":
            bound(root, state, own[0])
        return own[0]["id"] if own[0]["state"] in ("ready", "running") else None
    if (
        marker(root, key).exists()
        or key in grants
        or not (Path(root) / "Pending" / (key + ".json")).exists()
    ):
        return None
    validate(root, state, *S.pending(root, key))
    cid = uuid.uuid4().hex
    S.atomic(marker(root, key), dict(approval=state["approval"], claim=cid))
    S.atomic(
        S.grant_path(root, key),
        dict(
            version=1,
            id=key,
            commit=p["commit"],
            routine=p["registry"]["routine"]["id"],
            record_sha256=p["raw"],
            queued_at=clock(),
            priority=0,
            status="ready",
            claim=None,
            revision=1,
            admitted_by="exact",
            approval=state["approval"],
        ),
    )
    return cid


def bound(root, state, c):
    check(root, state)
    p = state["pins"]
    key = p["id"]
    g = S.load(S.grant_path(root, key))
    require(
        S.load(marker(root, key)) == dict(approval=state["approval"], claim=c["id"])
        and g["admitted_by"] == "exact"
        and g["approval"] == state["approval"]
        and g["claim"] == c["id"]
        and g["status"] == "claimed"
        and g["revision"] == 2
        and g["commit"] == p["commit"]
        and g["id"] == key
        and g["record_sha256"] == p["raw"]
        and g["routine"] == c["routine"]["id"]
        and c["routine"] == p["registry"]["routine"]
        and c["ids"] == [key]
        and c["pins"] == {key: p["commit"]}
        and c["attempt"] == 1
        and c["publication_authority"] is False
        and c["tests"] == {key: c["routine"]["cases"]}
        and c["record_sha256"] == {key: p["raw"]}
        and c["pending_semantic_sha256"] == {key: p["semantic"]},
        "Exact claim changed",
    )


def dispatch(root, state, c, cid, stages, repo):
    require(
        c["id"] == cid
        and c["state"] == "ready"
        and not c["uncertain"]
        and c["stage_runs"] == stages.index(c["stage"]),
        "No repeat stage",
    )
    bound(root, state, c)
    p = state["pins"]
    if c["stage"] == "freeze":
        validate(root, state, *S.pending(root, p["id"]))
    else:
        require(
            c["accepted"] == [p["id"]]
            and S.SHA.fullmatch(c["combined"])
            and F.git("rev-parse", c["combined"] + "^{tree}", cwd=repo) == p["tree"],
            "Different frozen tree",
        )


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    commands = cli.add_subparsers(dest="action", required=True)
    commands.add_parser("status")
    stage = commands.add_parser(
        "stage", help="Write an offline contribution using normal Foundry fields"
    )
    stage.add_argument("--base", required=True)
    stage.add_argument("--head", default="HEAD")
    for field in F.FIELDS:
        stage.add_argument("--" + field, required=True)
    for field in F.LISTS:
        stage.add_argument("--" + field, action="append", default=[])
    stage.set_defaults(sample=False)
    for action in ("review", "arm", "disarm"):
        sub = commands.add_parser(action)
        if action != "disarm":
            sub.add_argument("record", type=Path)
            sub.add_argument("--checkout", type=Path, required=True)
            sub.add_argument("--routine", required=True)
        if action != "review":
            sub.add_argument("--approval", required=True)
            sub.add_argument("--apply", action="store_true", required=True)
    a = cli.parse_args()
    if a.action == "stage":
        import os

        if os.name == "nt":
            from UnrealLease import reserve

            reserve(8 << 20, 1 << 20)
        F.submit(a, F.ROOT.parent / "ExactStaging")
        return
    if a.action == "status":
        result = current(F.ROOT)
    elif a.action == "disarm":
        result = disarm(F.ROOT, a.approval)
    elif a.action == "arm":
        result = arm(F.ROOT, a.record, a.checkout, a.routine, a.approval)
    else:
        result = review(F.ROOT, a.record, a.checkout, a.routine)
    if a.action == "review":
        result = dict(approval=result["approval"], pins=result["pins"], read_only=True)
    print(json.dumps(result, sort_keys=True, indent=2))


if __name__ == "__main__":
    main()
