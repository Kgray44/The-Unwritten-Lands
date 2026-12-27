"""Read-only First Valley technical receipt review. No launch or registration."""

import argparse
import hashlib
import json
import math
from pathlib import Path
import re

import Foundry as F
import FoundrySchedulerState as S
import FoundryGameplayHarness as H

KIND = "foundry_backend_first_valley_v1"
CASE = "BackendFirstValley"
COMPATIBILITY = "Backend First Valley offscreen"
HEX64 = re.compile(r"[a-f0-9]{64}")
REVIEWED_FILES = [
    "Source/UnwrittenLands/FirstValley.inl",
    "Source/UnwrittenLands/Integration/FoundryBackendLook.h",
    "Source/UnwrittenLands/Integration/FoundryCapturePolicy.h",
    "Source/UnwrittenLands/Integration/FoundryGameplayBackend.cpp",
    "Source/UnwrittenLands/Integration/FoundryGameplayBackend.h",
    "Source/UnwrittenLands/Integration/FoundryViewportCapture.cpp",
    "Source/UnwrittenLands/Integration/FoundryViewportCapture.h",
    "Source/UnwrittenLands/UI/WayfinderHUD.cpp",
    "Source/UnwrittenLands/UI/WayfinderHUD.h",
    "Source/UnwrittenLands/UnwrittenLands.Build.cs",
    "Tests/Foundry/BackendLook.cpp",
    "Tests/Integration/FoundryCapturePolicy.cpp",
    "Tests/Integration/TestFoundryViewportCaptureSource.py",
    "Tools/FoundryGameplayHarness.py",
    "Tools/TestFoundryGameplayHarness.py",
    "Tools/TestFoundryGameplayNativeSource.py",
    "docs/Foundry/BackendGameplay.md",
    "docs/Foundry/Gameplay-Backend-Harness.md",
]
_UNBOUND = object()


def zero(x):
    return type(x) is int and x == 0


def req(ok, msg):
    S.require(ok, msg)


def canonical(x):
    return json.dumps(x, sort_keys=True, separators=(",", ":"), allow_nan=False).encode("utf8")


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def regular(p, limit):
    req(
        p.is_file()
        and p.resolve() == p.absolute()
        and not p.is_symlink()
        and 0 < p.stat().st_size <= limit,
        "Exact bounded local evidence: " + str(p),
    )
    raw = p.read_bytes()
    req(0 < len(raw) <= limit, "Evidence size changed")
    return raw


def read(p, expected=_UNBOUND):
    raw = regular(p, 1 << 20)
    if expected is not _UNBOUND:
        req(
            isinstance(expected, str) and HEX64.fullmatch(expected) and digest(raw) == expected,
            "Exact evidence hash mismatch: " + p.name,
        )
    return S.decode_record(raw)


def pin(p, expected, limit=1 << 20):
    req(
        HEX64.fullmatch(expected) and digest(regular(p, limit)) == expected,
        "Exact evidence pin mismatch: " + p.name,
    )
    return p


def evidence(root, run):
    req(S.ID.fullmatch(run), "Exact native run ID")
    return root / "Evidence" / ("foundry-backend-" + run)


def profile(root, run):
    return root / "Tests" / ("WayfinderTest-Foundry-Backend-" + run)


def gate(root):
    req(not (root / "gaming-mode.gate").exists(), "Gaming gate; no dispatch or evidence hashing")


def fixed_actions():
    rows = [
        ("wait_ready", 120000, {}),
        ("screenshot", 20000, {"name": "title"}),
        ("menu_select", 4000, {"target": "explore"}),
        ("menu_select", 4000, {"target": "first_valley"}),
        ("menu_select", 30000, {"target": "confirm"}),
        ("wait_ready", 10000, {}),
        ("read_state", 1000, {}),
        ("move", 4000, {"forward": 1.0, "right": 0.0, "duration_ms": 1200}),
        ("look", 4000, {"yaw_deg": 15.0, "pitch_deg": 0.0}),
        ("screenshot", 20000, {"name": "first_valley"}),
        ("press", 4000, {"key": "F10"}),
        ("menu_select", 4000, {"target": "return_to_windward"}),
        ("menu_select", 30000, {"target": "leave"}),
        ("screenshot", 20000, {"name": "returned_title"}),
        ("exit", 1000, {}),
    ]
    return [
        dict(id=f"a{i:04d}", kind=k, timeout_ms=t, args=a) for i, (k, t, a) in enumerate(rows, 1)
    ]


def exact_core_plan(p, stage, batch, source, run, token, dll, build_sha, reviewed, root):
    req(
        p["schema"] == "foundry-first-backend-core-plan/v1"
        and p["stage"] == stage
        and p["batch"] == batch
        and p["source"] == source
        and p["reviewed_union"] == reviewed
        and p["run"] == run
        and p["token"] == token
        and p["profile"] == profile(root, run).as_posix()
        and p["publication_authority"] is False
        and p["owner_activation"] is False,
        "Exact fixed Core backend plan identity",
    )
    req(
        p["reviewed_source_files"] == REVIEWED_FILES
        and p["core_cache"] == str(root / "IntegrationNative"),
        "Exact reviewed native source closure",
    )
    if stage == "run":
        req(
            canonical(p["actions"]) == canonical(fixed_actions())
            and p["max_duration_ms"] == 300000
            and p["dll_sha256"] == dll
            and p["build_sha256"] == build_sha,
            "Exact fixed backend plan/route/build",
        )


def route(q):
    rows = q["receipts"]
    req(
        q["outcome"] == "pass"
        and zero(q["actual_exit"])
        and len(rows) == 15
        and all(
            r["action_id"] == a["id"] and r["kind"] == a["kind"] and r["status"] == "pass"
            for r, a in zip(rows, fixed_actions())
        ),
        "Complete actual fixed 15-action route required",
    )
    s = [r["state"] for r in rows]
    req(
        s[0]["ready"] and s[0]["menu"] == s[1]["menu"] == "title" and s[2]["menu"] == "destination",
        "Actual title and destination menu",
    )
    req(
        all(
            s[i]["world"] == "first_valley" and s[i]["menu"] == "none" and s[i]["ready"]
            for i in (4, 5, 6, 7, 8, 9)
        ),
        "Actual First Valley normal traversal",
    )
    p0, p1 = s[6]["position_cm"], s[7]["position_cm"]
    req(
        p0 is not None and p1 is not None and math.dist(p0[:2], p1[:2]) >= 20,
        "Actual horizontal movement",
    )
    yaw0, yaw1 = s[7]["yaw_deg"], s[8]["yaw_deg"]
    req(
        yaw0 is not None and yaw1 is not None and abs(((yaw1 - yaw0 + 180) % 360 - 180) - 15) <= 2,
        "Actual effective camera yaw",
    )
    req(
        s[10]["menu"] == "pause"
        and s[12]["world"] == "windward"
        and s[12]["menu"] == s[13]["menu"] == "title"
        and s[13]["ready"],
        "Actual return to Windward title",
    )
    req(
        all(rows[i]["screenshot"] is not None for i in (1, 9, 13)),
        "Three actual checked viewport captures",
    )
    return dict(
        title=True,
        first_valley=True,
        move_cm=math.dist(p0[:2], p1[:2]),
        yaw_delta_deg=((yaw1 - yaw0 + 180) % 360 - 180),
        returned=True,
        screenshots=3,
    )


def validate_run(root, batch, source, run, token, dll, build_sha, reviewed, editor):
    gate(root)
    e = evidence(root, run)
    req(
        S.SHA.fullmatch(source)
        and S.ID.fullmatch(token)
        and HEX64.fullmatch(dll)
        and HEX64.fullmatch(build_sha),
        "Exact typed run/build fingerprints",
    )
    p = read(e / "plan.json")
    exact_core_plan(p, "run", batch, source, run, token, dll, build_sha, reviewed, root)
    folder = root / "Coordination/Integration/Active" / batch
    bpath = folder / ("backend-build-" + source[:12] + ".json")
    proof = read(bpath, p["backend_build_sha256"])
    stamp = (
        "#pragma once\nnamespace Genesis::RunningBuild\n{\n"
        '    inline constexpr auto Title = TEXT("Foundry private backend");\n'
        f'    inline constexpr auto Revision = TEXT("{source}");\n'
        "}\n"
    ).encode("ascii")
    req(
        read(folder / "build.json", build_sha) == dict(combined=source, dll=dll)
        and proof["source"] == source
        and proof["dll_sha256"] == dll
        and proof["stamp_sha256"] == digest(stamp)
        and zero(proof["actual_exit"]),
        "Exact actual stamped backend build receipt",
    )
    build_lease = Path(proof["lease"])
    log = Path(proof["process_log"])
    req(
        build_lease.parent == root / "Evidence"
        and build_lease.name.startswith("window-core-")
        and build_lease.suffix == ".json"
        and log.parent.parent == root / "Evidence"
        and log.name == "process.log"
        and log.parent.name.startswith("foundry-backend-"),
        "Exact local stamped build paths",
    )
    qbuild = read(build_lease)
    build_run = log.parent.name.removeprefix("foundry-backend-")
    req(
        S.ID.fullmatch(build_run)
        and qbuild["owner"] == "core"
        and qbuild["job"] == "FoundryBackend-build-" + build_run
        and qbuild["revision"] == source
        and qbuild["outcome"] == "released"
        and zero(qbuild["code"])
        and zero(qbuild["childCode"])
        and qbuild["contended"] is False,
        "Exact released actual stamped build lease",
    )
    pin(log.parent / "UnrealBuild.log", proof["build_log_sha256"], 64 << 20)
    term = read(e / "core-terminal.json")
    req(
        zero(term["code"])
        and term["plan_sha256"] == digest(canonical(p))
        and term["publication_authority"] is False,
        "Exact Core terminal",
    )
    child = read(e / "child-result.json", term["child_result_sha256"])
    req(
        child["stage"] == "run"
        and zero(child["actual_exit"])
        and zero(child["code"])
        and child["native_execution_verified"] is True
        and child["visual_acceptance"] is False
        and child["publication_authority"] is False,
        "Exact actual backend terminal",
    )
    proc = read(e / "actual-process.json", child["process_sha256"])
    start = read(e / "actual-process-start.json")
    req(
        start == {k: v for k, v in proc.items() if k not in ("actual_exit", "lease_code")}
        and proc["source"] == source
        and proc["actual_dll_sha256"] == dll
        and proc["token"] == token
        and zero(proc["actual_exit"])
        and zero(proc["lease_code"])
        and type(proc["pid"]) is int
        and proc["pid"] > 0
        and type(proc["started"]) in (int, float)
        and math.isfinite(proc["started"])
        and proc["started"] > 0,
        "Exact actual native PID/start/source/DLL evidence",
    )
    argv = proc["argv"]
    expected = [
        "/Game/UnwrittenLands/Worlds/Maps/L_Windward",
        "-game",
        "-NoLiveCoding",
        "-NoAutoRecompile",
        "-NoP4",
        "-NoRestoreOpenAssets",
        "-unattended",
        "-RenderOffscreen",
        "-nosplash",
        "-NoSound",
        "-Windowed",
        "-ForceRes",
        "-ResX=1280",
        "-ResY=720",
        "-SaveToUserDir",
        "-WaymarkTest",
        "-FoundryBackend",
        "-UserDir=" + profile(root, run).as_posix(),
        "-abslog=" + str(e / "Game.log"),
        "-FoundryRunId=" + run,
        "-FoundrySource=" + source,
        "-FoundryDLLSHA256=" + dll,
        "-FoundryStartToken=" + token,
        "-FoundryPlanSHA256=" + proc["plan_sha256"],
    ]
    req(
        type(argv) is list
        and len(argv) == len(expected) + 2
        and Path(argv[0]) == editor
        and Path(argv[1]) == root / "IntegrationNative/UnwrittenLands.uproject"
        and argv[2:] == expected,
        "Exact actual offscreen/no-sound private editor argv",
    )
    lease_path = Path(proc["lease"])
    req(
        lease_path.parent == root / "Evidence"
        and lease_path.name.startswith("window-core-")
        and lease_path.suffix == ".json",
        "Exact owned lease receipt path",
    )
    lease = read(lease_path)
    req(
        lease["owner"] == "core"
        and lease["job"] == "FoundryBackend-run-" + run
        and lease["revision"] == source
        and lease["outcome"] == "released"
        and zero(lease["code"])
        and zero(lease["childCode"])
        and lease["contended"] is False
        and lease["started"] <= proc["started"] <= lease["finished"],
        "Exact released uncontended native lease",
    )
    raw = regular(e / "Game.log", 64 << 20)
    req(digest(raw) == child["raw_log_sha256"], "Exact raw native log hash")
    lines = raw.decode("utf8", errors="replace").splitlines()
    stamps = [line.split("GENESIS_BUILD ", 1)[1] for line in lines if "GENESIS_BUILD " in line]
    exits = [line for line in lines if "LogExit: Exiting" in line]
    req(
        stamps == ["Foundry private backend revision=" + source]
        and len(exits) == 1
        and exits[0].endswith("LogExit: Exiting.")
        and not any("Fatal error" in line or "YIELD player" in line for line in lines),
        "Actual full embedded build and clean exit",
    )
    looks = [line for line in lines if "FOUNDRY_LOOK_INPUT " in line]
    req(
        len(looks) == 1 and "yaw_deg=15.000000 pitch_deg=0.000000" in looks[0],
        "Actual logged camera input",
    )
    actual = H.inspect(
        root,
        run,
        source,
        dll,
        proc["plan_sha256"],
        proc["pid"],
        token,
        exit_code=0,
        mode="native_receipt_review",
    )
    stored = read(e / "host-review.json", child["host_review_sha256"])
    req(
        canonical(actual) == canonical(stored)
        and canonical(route(actual)) == canonical(child["route"]),
        "Actual mailbox and independent route proof differ",
    )
    plan = H.parse(regular(profile(root, run) / "BackendHarness/plan.json", 65536))
    req(
        canonical(plan["actions"]) == canonical(fixed_actions())
        and plan["max_duration_ms"] == 300000,
        "Mailbox differs from fixed route",
    )
    pinned = [
        folder / "build.json",
        bpath,
        build_lease,
        log.parent / "UnrealBuild.log",
        e / "plan.json",
        e / "core-terminal.json",
        e / "child-result.json",
        e / "actual-process-start.json",
        e / "actual-process.json",
        e / "host-review.json",
        e / "Game.log",
        lease_path,
        profile(root, run) / "BackendHarness/plan.json",
    ]
    pinned += [
        profile(root, run) / "BackendHarness/receipts" / (a["id"] + ".json")
        for a in fixed_actions()
    ]
    pinned += [
        profile(root, run) / "BackendHarness/screenshots" / (a["args"]["name"] + ".png")
        for a in fixed_actions()
        if a["kind"] == "screenshot"
    ]
    return dict(
        route=child["route"],
        pid=proc["pid"],
        started=proc["started"],
        evidence=[dict(path=str(x), sha256=digest(regular(x, 64 << 20))) for x in pinned],
    )


def source_check(repo, base, source, combined, tree, files):
    for value in (base, source, combined, tree):
        req(type(value) is str and S.SHA.fullmatch(value), "Full reviewed Git identity required")
    req(
        source != base and combined != base and files and F.delta(repo, base, source) == files,
        "Exact source delta required",
    )
    F.git("merge-base", "--is-ancestor", base, source, cwd=repo)
    req(
        not F.git("rev-list", "--merges", base + ".." + source, cwd=repo), "Linear history required"
    )
    req(
        F.git("rev-parse", source + "^{tree}", cwd=repo) == tree
        and F.git("show", "-s", "--format=%P:%T", combined, cwd=repo) == base + ":" + tree,
        "Exact reviewed source and frozen tree required",
    )


def review(
    repo,
    *,
    claim,
    batch,
    run,
    source,
    base,
    tree,
    session_sha256,
    claim_sha256,
    helper_sha256,
    editor,
):
    # These independent pins come from the operator, never the submitted record.
    root = F.ROOT.parent.parent
    gate(root)
    req(all(type(k) is str and S.ID.fullmatch(k) for k in (claim, batch, run)), "Exact receipt IDs")
    req(
        all(
            type(h) is str and HEX64.fullmatch(h)
            for h in (session_sha256, claim_sha256, helper_sha256)
        ),
        "Exact trusted hashes required",
    )
    req(editor.is_absolute() and editor.name == "UnrealEditor.exe", "Expected editor path")
    c = read(S.claim_path(F.ROOT, claim), claim_sha256)
    q = read(F.ROOT / "Results" / batch / run / "session.json", session_sha256)
    req(
        c["id"] == claim
        and c["batch"] == batch
        and c["state"] == "completed"
        and c["stage"] == "test"
        and c["publication_authority"] is False
        and c["uncertain"] is False
        and c["child"] is None
        and c["result"]["complete"] is True,
        "Only completed private technical receipts",
    )
    req(
        len(c["ids"]) == 1 and c["accepted"] == c["ids"] and S.ID.fullmatch(c["ids"][0]),
        "Single admitted source only",
    )
    key = c["ids"][0]
    r = c["routine"]
    req(
        r["kind"] == KIND
        and r["reviewed_source"] == source
        and r["baseline"] == base
        and r["profile"] == "default"
        and r["cases"] == [CASE]
        and r["assets"] == []
        and r["compatibility"] == COMPATIBILITY
        and r["enabled"] is True
        and type(r["max_batch"]) is int
        and r["max_batch"] == 1
        and c["pins"] == {key: source}
        and c["tests"] == {key: [CASE]},
        "Wrong route or source",
    )
    folder = F.ROOT / "Active" / batch
    S.validate_frozen(F.ROOT, c, read(folder / "batch.json"))
    row = read(folder / (key + ".json"))
    req(
        row["base"] == base
        and row["rollbackCommit"] == c["combined"]
        and row["repository"] == F.REPO
        and row["sample"] is False
        and row["profile"] == "default"
        and row["compatibility"] == COMPATIBILITY
        and row["depends"] == []
        and row["assets"] == [],
        "Changed frozen contribution",
    )
    source_check(repo, base, source, c["combined"], tree, row["files"])
    req(
        q["kind"] == KIND
        and q["case"] == CASE
        and q["source"] == c["combined"]
        and q["batch"] == batch
        and q["claim"] == claim
        and q["run"] == run
        and q["helper_sha256"] == helper_sha256
        and q["build_sha256"] == c["build_proof_sha256"]
        and type(q["attempt"]) is int
        and q["attempt"] == c["attempt"]
        and type(q["stage_run"]) is int
        and q["stage_run"] == c["stage_runs"]
        and zero(q["code"]),
        "Different session, helper, build or attempt",
    )
    proof = validate_run(
        root, batch, c["combined"], run, q["token"], q["dll"], q["build_sha256"], source, editor
    )
    req(canonical(proof) == canonical(q["proof"]), "Fresh reparse differs from pinned proof")
    return dict(
        route=proof["route"],
        evidence_count=len(proof["evidence"]),
        receipt_review=True,
        new_native=False,
        visual_acceptance=False,
        publication_authority=False,
    )


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for field in (
        "claim",
        "batch",
        "run",
        "source",
        "base",
        "tree",
        "session_sha256",
        "claim_sha256",
        "helper_sha256",
    ):
        parser.add_argument("--" + field.replace("_", "-"), required=True)
    parser.add_argument("--editor", type=Path, required=True)
    print(
        json.dumps(
            review(Path(__file__).resolve().parents[1], **vars(parser.parse_args())), indent=2
        )
    )
