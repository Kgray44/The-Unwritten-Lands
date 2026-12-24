"""Single Win64 development worker. Run from the primary repository, never the snapshot."""

import contextlib
import hashlib
import json
import msvcrt
import os
from pathlib import Path
import re
import subprocess as sp
import time
import threading
import sys
import Retention

import psutil
import DStorageProfile

ROOT = Path(r"D:\UnwrittenLands")
UE = Path.home() / "Epic Games/UE_5.9"
SLOTS = ROOT / "Slots"
SRC = ROOT / "Source"
LOG = ROOT / "Evidence"
PENDING = ROOT / "pending.json"
ACTIVE = ROOT / "active.json"
LATEST = ROOT / "latest.json"
GUARD = Path.home() / "AppData/Local/AeroStorageWatch/ReserveGuard.ps1"
D_ONLY = os.environ.get("UNWRITTEN_D_BUILD") == "1"
D_ENV = {}
D_START_C = None
_HELD_LOCKS=set()
_DIAGNOSTIC_WORKSPACE=None
if D_ONLY:
    D_ENV = DStorageProfile.environment()
    os.environ.update(D_ENV)



def load(file):
    return json.loads(file.read_text(encoding="utf-8-sig"))


def write(file, data):
    tmp = file.with_suffix(".part")
    with tmp.open("w", encoding="utf-8") as f:
        json.dump(data, f, indent=2)
        f.flush()
        os.fsync(f.fileno())
    # A short-lived Windows reader can deny delete sharing on the previous
    # receipt. Keep the old record visible until the complete new one wins.
    for delay in (.01, .02, .04, .08, .16, None):
        try:
            os.replace(tmp, file)
            return
        except OSError as error:
            if delay is None or getattr(error, "winerror", None) not in (5, 32, 33):
                raise
            time.sleep(delay)


@contextlib.contextmanager
def lock(name):
    with (ROOT / (name + ".lock")).open("a+b") as handle:
        handle.seek(0)
        msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
        key=(name,threading.get_ident())
        _HELD_LOCKS.add(key)
        try:
            yield
        finally:
            _HELD_LOCKS.remove(key)
            handle.seek(0)
            msvcrt.locking(handle.fileno(), msvcrt.LK_UNLCK, 1)


def preflight():
    global D_START_C
    c_est,d_est=DStorageProfile.estimates(D_ONLY)
    if D_ONLY and D_START_C is None:
        D_START_C=DStorageProfile.shutil.disk_usage("C:/").free
    if D_ONLY and not DStorageProfile.runtime_allowed(DStorageProfile.shutil.disk_usage("C:/").free,DStorageProfile.shutil.disk_usage("D:/").free,D_START_C):
        raise RuntimeError("D-focused build reached monitored storage budget")
    sp.run(
        [
            "powershell.exe",
            "-NoProfile",
            "-ExecutionPolicy",
            "Bypass",
            "-File",
            str(GUARD),
            "-EstimatedCBytes",
            str(c_est),
            "-EstimatedDBytes",
            str(d_est),
        ],
        check=True,
    )


def playing(*, review_pid=None):
    # Explicit owner gaming mode persists across games and launchers.
    # Do not admit a new native phase until the owner clears the marker.
    if (ROOT / "gaming-mode.gate").exists():
        return True
    if any(ROOT.glob("lease-*")):
        return True
    # Allow a switch between Play and Showcase before admitting more work.
    # This does not hold the registry lock or delay either launcher.
    try:
        # Read time *after* stat so a concurrent exit cannot appear newer
        # than this check. Allow for the filesystem's clock granularity.
        ended = (ROOT / "last-player-exit").stat().st_mtime
        age = time.time() - ended
        if -1. <= age < 30:
            return True
    except FileNotFoundError:
        pass
    for p in psutil.process_iter(["name"]):
        name = (p.info["name"] or "").lower()
        # The owner explicitly plays Battlefield 6 while development runs.
        # Exact observed game executable; never inspect or control its UI.
        if name=="bf6.exe":
            return True
        if re.fullmatch(r"(unwrittenlands|unrealgame)(-win64-\w+)?\.exe", name):
            if review_pid is not None and name == "unwrittenlands.exe":
                try:
                    # Only a private offscreen capture under this review's
                    # wrapper. A normal game or second process still wins.
                    if p.pid == review_pid or any(parent.pid == review_pid for parent in p.parents()):
                        args = {s.lower() for s in p.cmdline()}
                        if {"-unattended", "-renderoffscreen", "-savetouserdir"} <= args and any(
                            Path(s.split("=",1)[1]).resolve().parent == (ROOT/"Tests").resolve()
                            for s in args if s.startswith("-userdir=")
                        ):
                            continue
                except psutil.NoSuchProcess:
                    # The bootstrapper can exit while enumerating parents.
                    # A vanished ancestor is insufficient to exempt a live game.
                    if not p.is_running():
                        continue
                    return True
                except (OSError, psutil.Error, ValueError):
                    return True
            return True
        if name == "unrealeditor.exe":
            try:
                if any("unwrittenlands.uproject" in v.lower() for v in p.cmdline()):
                    # Reviews may start the editor directly or through a
                    # leased wrapper. Never exempt other project sessions.
                    if review_pid is not None and (
                        p.pid == review_pid or any(parent.pid == review_pid for parent in p.parents())
                    ):
                        continue
                    return True
            except psutil.NoSuchProcess:
                continue
            except psutil.AccessDenied:
                return True
    return False


def editor_yield_env(args,env):
    """Private editor game uses a distinct cooperative-yield environment key."""
    flags={str(x).lower() for x in args[1:]}
    if Path(args[0]).name.lower()!="unrealeditor.exe" or not {"-game","-unattended","-renderoffscreen","-waymarktest"}<=flags or not env:
        return env
    signal=env.get("UNWRITTEN_SMOKE_SIGNAL")
    if not signal:return env
    path=Path(signal).resolve()
    if path.parent!=(ROOT/"Evidence").resolve() or path.suffix!=".yield":
        raise RuntimeError("Unexpected private editor yield location")
    return {**env,"UNWRITTEN_REVIEW_YIELD":str(path)}

def start_phase(args, out, *, env=None):
    # Hashing the stage and checking storage can take seconds. The launcher
    # may have acquired a lease in that gap. Check again under its lock,
    # then release immediately so the player never waits for the phase.
    if D_ONLY:
        args=DStorageProfile.force_local(args)
        env=dict(os.environ if env is None else env,**D_ENV)
    env=editor_yield_env(args,env)
    while True:
        player_window()
        preflight()
        with contextlib.ExitStack() as stack:
            try:
                stack.enter_context(lock("registry"))
            except PermissionError:
                time.sleep(.25)
                continue
            if playing():
                continue
            return sp.Popen(
                args,
                stdout=out,
                env=env,
                stderr=sp.STDOUT,
                creationflags=sp.CREATE_NO_WINDOW | sp.BELOW_NORMAL_PRIORITY_CLASS,
            )


class PhaseFailed(RuntimeError):
    def __init__(self,log,code):
        self.log=Path(log)
        self.code=code
        super().__init__(f"{self.log.name} exit {code}")


def run(args, log):
    with log.open("ab") as out:
        p = start_phase(args, out)
        while True:
            try:
                code = p.wait(timeout=10 if D_ONLY else 100)
                break
            except sp.TimeoutExpired:
                try:
                    preflight()
                except Exception:
                    if D_ONLY and p.poll() is None:
                        # Only this admitted phase's descendants. Preserve the
                        # staged slot and receipts for normal recovery.
                        root=psutil.Process(p.pid)
                        children=root.children(recursive=True)
                        for child in reversed(children):
                            try: child.terminate()
                            except psutil.NoSuchProcess: pass
                        try: root.terminate()
                        except psutil.NoSuchProcess: pass
                        _,alive=psutil.wait_procs(children+[root],timeout=5)
                        for child in alive:
                            try: child.kill()
                            except psutil.NoSuchProcess: pass
                    raise
        if code:
            raise PhaseFailed(log,code)


def riverbank_saves(profile):
    folder = profile / "Saved/SaveGames"
    if folder.resolve() != profile / "Saved/SaveGames" or not folder.is_dir():
        raise RuntimeError("Missing or redirected Riverbank saves")
    saves = {}
    for p in folder.glob("*.sav"):
        if not re.fullmatch(r"Probe_[0-9]+_[A-F0-9]{32}\.sav", p.name) or p.resolve() != p or not p.is_file():
            raise RuntimeError("Unexpected Riverbank save")
        saves[p.name] = hashlib.sha256(p.read_bytes()).digest()
    if len(saves) != 2:
        raise RuntimeError("Expected two private Riverbank saves")
    return saves


def run_smoke(args, process_log, *, restoring=None, prior=None, lantern_seed=None):
    """A player can arrive after admission. Only the private test can yield."""
    from Performance.Governor.Handoff import wait_for_phase
    def argument(key):
        value, = (str(s).split("=", 1)[1] for s in args if str(s).lower().startswith(key))
        return Path(value)
    profile, log = argument("-userdir="), argument("-abslog=")
    files = ((profile, ROOT / "Tests"), (log, LOG), (process_log, LOG))
    def validate():
        for path, parent in files:
            if (path.parent != parent or path.resolve() != parent.resolve() / path.name
                    or path.is_symlink() or getattr(path, "is_junction", lambda: False)()):
                raise RuntimeError("Private smoke paths required")
        if not re.fullmatch(r"(?:BookRoute-[A-Za-z]+|PlayerProof-Window)?[0-9]{3,}", profile.name):
            raise RuntimeError("Unexpected smoke profile")
        if restoring is not None:
            match = re.fullmatch(r"BookRoute-Riverbank([0-9]{3,})", profile.name)
            if (not match or log.name != match[1] + "-RiverbankReturn.log"
                    or process_log.name != match[1] + "-RiverbankReturnProcess.log"
                    or "-WaymarkTest" not in args or "-SaveToUserDir" not in args
                    or riverbank_saves(profile) != restoring):
                raise RuntimeError("Invalid Riverbank return")
    validate()
    if lantern_seed is not None:
        if restoring is not None or prior is not None or "-LanternTwinSmoke" not in args or "-WaymarkTest" not in args or "-SaveToUserDir" not in args:
            raise RuntimeError("Unexpected seeded private comparison")
        import LanternQualification
    if prior is not None:
        # Recheck completed first visits after an interrupted restart test.
        # The restart itself always launches and still requires new logs.
        data = log.read_text(errors="replace")
        if (restoring is not None or not profile.is_dir() or not process_log.is_file()
                or not matches_build(data, prior) or data.count("Log file closed,") != 1
                or "LogExit: Exiting." not in data or "GENESIS_SMOKE YIELD" in data
                or not log.name.startswith(f"{prior['id']:03}-")
                or any(str(arg) not in data for arg in [f"-UserDir={profile}", f"-abslog={log}", "-GenesisPackageSmoke"])):
            raise RuntimeError("Unverified prior visit " + log.name)
        return
    if (restoring is None and profile.exists()) or log.exists() or process_log.exists():
        raise RuntimeError("Smoke requires fresh evidence")
    while True:
        if lantern_seed is not None:
            LanternQualification.prepare_seed(ROOT,profile,*lantern_seed)
        attempt = str(time.time_ns())
        signal = LOG / ("smoke-" + attempt + ".yield")
        env = {**os.environ, "UNWRITTEN_REVIEW_ROOT": str(ROOT), "UNWRITTEN_SMOKE_SIGNAL": str(signal)}
        with process_log.open("ab") as out:
            child = start_phase([*args, "-GenesisPackageSmoke"], out, env=env)
            code, overlap = wait_for_phase(child, lambda: playing(review_pid=child.pid),
                                            lambda: signal.touch(exist_ok=False), preflight)
        if not code:
            return
        # Never relabel a crash as a player interruption. A zero exit with
        # observed overlap is also ineligible for a performance receipt.
        acknowledged = log.exists() and "GENESIS_SMOKE YIELD player launch" in log.read_text(errors="replace")
        if code != 75 or not (acknowledged or (overlap and child.returncode == 0)):
            raise RuntimeError(f"{process_log.name} exit {code}")
        player_window()
        preflight()
        validate()
        # A yielded return may archive its own logs, never its input saves.
        for path, _ in (files if restoring is None else files[1:]):
            if path.exists():
                partial = path.with_name(path.name + ".partial-" + attempt)
                if partial.exists():
                    raise RuntimeError("Prior smoke evidence exists")
                path.rename(partial)


def build_header(job):
    # Embed the exact request in the game, independent of the launch path or latest.json.
    seq, sha = job["id"], job["sha"]
    if type(seq) is not int or seq < 1 or not re.fullmatch("[a-f0-9]{40}", sha):
        raise ValueError("Invalid build identity")
    return (f'#pragma once\nnamespace Genesis::RunningBuild\n{{\n'
            f'    inline constexpr auto Title = TEXT("Build {seq}");\n'
            f'    inline constexpr auto Revision = TEXT("{sha[:8]}");\n}}\n')


def matches_build(data, job):
    stamps = re.findall(r"GENESIS_BUILD ([^\r\n]*)", data)
    return stamps == [f"Build {job['id']} revision={job['sha'][:8]}"]


def worker_owned():
    return ("worker",threading.get_ident()) in _HELD_LOCKS


def verify_diagnostic_job(job):
    """Existing active/slot/request identity; never reserves or retires a job."""
    if not D_ONLY or not worker_owned():raise RuntimeError("Diagnostic requires the canonical D-only worker lock")
    build_header(job) # validate full SHA and positive integer identity before constructing paths
    seq=job["id"];slot=SLOTS/str(seq);request=LOG/f"{seq:03}-request.json"
    for path in (ROOT,ACTIVE,slot,slot/"receipt.json",request):
        Retention.regular(path)
    if load(ACTIVE)!=job or load(slot/"receipt.json")!=job or load(request)!=job or load(LATEST)["id"]>=seq:
        raise RuntimeError("Diagnostic active/request/slot identity changed")


@contextlib.contextmanager
def diagnostic_workspace(job,purpose,*,reuse=None):
    """Native study wrapper scope; source, index and private ledger are isolated.

    The caller must already hold the existing worker lock, reserve the exact
    job under the registry lock and independently attest terminal state. This
    helper does not launch an editor, stage a package or change latest.json.
    """
    global SRC,_DIAGNOSTIC_WORKSPACE
    import DiagnosticSnapshot
    verify_diagnostic_job(job)
    if SRC!=ROOT/"Source" or _DIAGNOSTIC_WORKSPACE is not None:
        raise RuntimeError("Nested or manually redirected diagnostic source refused")
    player_window();preflight()
    workspace=DiagnosticSnapshot.allocate(ROOT,job,purpose,worker_owned=worker_owned(),d_only=D_ONLY,reuse=reuse)
    original=SRC;SRC=workspace.source;_DIAGNOSTIC_WORKSPACE=workspace
    try:
        yield workspace
    finally:
        # Do not retire or delete on exceptions, cancellation, active native
        # processes or uncertain termination. The exact reservation survives.
        _DIAGNOSTIC_WORKSPACE=None;SRC=original


def validate_snapshot_owner(job):
    if _DIAGNOSTIC_WORKSPACE is None:
        if SRC!=ROOT/"Source":raise RuntimeError("Unknown noncanonical snapshot")
        return
    verify_diagnostic_job(job);_DIAGNOSTIC_WORKSPACE.validate(job)
    if SRC!=_DIAGNOSTIC_WORKSPACE.source:raise RuntimeError("Diagnostic source changed")


def retire_diagnostic_workspace(workspace,job,*,terminal_verified):
    import DiagnosticSnapshot
    if workspace is not _DIAGNOSTIC_WORKSPACE or SRC!=workspace.source:
        raise RuntimeError("Diagnostic retirement requires its active local workspace")
    verify_diagnostic_job(job)
    key=f"{job['id']:03}";slot=SLOTS/str(job["id"])
    if ({x.name for x in slot.iterdir()}!={"receipt.json"} or
            any((LOG/f"{key}-{tag}.log").exists() for tag in ("Game","UAT")) or
            (LOG/f"{key}-verified.json").exists()):
        raise RuntimeError("Diagnostic retirement requires a nonpublishing exact terminal slot")
    native={"unrealeditor.exe","unrealeditor-cmd.exe","unwrittenlands.exe","unwrittenlands-win64-shipping.exe"}
    if any((proc.info["name"] or "").lower() in native for proc in psutil.process_iter(["name"])):
        raise RuntimeError("Native process still present; diagnostic reservation preserved")
    DiagnosticSnapshot.retire(workspace,job,worker_owned=worker_owned(),terminal_verified=terminal_verified)


def snapshot_admission(job, *, workspace=None):
    """Read-only full source check; the report is durable even on failure."""
    import SnapshotAdmission as A
    import LanternPrivate
    expected=A.tracked_inputs(job["sha"]);outfit_issues=[];ledger_issues=[];cleanup=[]
    if sp.run(["git","cat-file","-e",job["sha"]+":Tools/LocalOutfit.py"]).returncode==0:
        import LocalOutfit
        manifest=sp.check_output(["git","show",job["sha"]+":Tools/LocalOutfit.py"])
        if Path(LocalOutfit.__file__).read_bytes().replace(b"\r\n",b"\n")!=manifest:
            outfit_issues.append({"path":str(LocalOutfit.__file__),"reason":"Local outfit manifest differs from the queued revision"})
        else:
            extra,issues=A.review_outfits(Path(__file__).resolve().parents[1],SRC,LocalOutfit.TAILOR,LocalOutfit.BOUND)
            expected.update(extra);outfit_issues.extend(issues)
    if workspace is None:
        try:
            _,paths=LanternPrivate.review_cleanup(ROOT,SRC)
            cleanup=[p.relative_to(SRC).as_posix() for p in paths]
        except (OSError,RuntimeError,ValueError,TypeError,KeyError) as exc:
            ledger_issues.append({"path":str(ROOT/"lantern-private-installed.json"),"reason":str(exc)})
    report=A.inspect(SRC,expected,cleanup)
    report.update(id=job["id"],sha=job["sha"],outfit_issues=outfit_issues,ledger_issues=ledger_issues)
    report["status"]="PASS" if A.admitted(report) else "BLOCKED"
    proof=LOG/f"{job['id']:03}-snapshot-admission-{time.time_ns()}.json"
    write(proof,report)
    if report["status"]!="PASS":
        prefix="Untracked snapshot input: "+report["unexpected"][0]["path"]+"; " if report["unexpected"] else ""
        raise RuntimeError(prefix+f"Snapshot admission blocked before retention: {proof} (unexpected={len(report['unexpected'])}, unsafe={len(report['unsafe'])}, outfit={len(outfit_issues)}, ledger={len(ledger_issues)})")
    return report

def snapshot(job):
    sha = job["sha"]
    import LanternPrivate
    workspace=_DIAGNOSTIC_WORKSPACE
    if workspace is not None:
        verify_diagnostic_job(job);workspace.validate(job)
        if SRC!=workspace.source:raise RuntimeError("Diagnostic snapshot source changed")
    elif SRC!=ROOT/"Source" or job.get("normal_snapshot_relative","Source")!="Source":
        raise RuntimeError("Use diagnostic_workspace for a noncanonical native snapshot")
    if workspace is not None and (workspace.ledger.exists() or workspace.index.exists()):
        # A fresh allocation must not have an old private asset ledger. An
        # interrupted native attempt is retained for explicit reconciliation.
        raise RuntimeError("Existing diagnostic snapshot index/private ledger preserved")
    if not re.fullmatch("[a-f0-9]{40}", sha):
        raise ValueError("Bad revision")
    if SRC.resolve() != SRC or SRC.is_junction():
        raise ValueError("Unsafe snapshot")
    snapshot_admission(job,workspace=workspace)
    if workspace is None:LanternPrivate.cleanup(ROOT,SRC)
    env = dict(os.environ, GIT_INDEX_FILE=str(workspace.index if workspace else ROOT / "snapshot.index"))
    sp.run(["git", "read-tree", sha], env=env, check=True)
    # checkout-index replaces tracked files but does not remove retired inputs.
    # Stop before building with any unexpected project code or native assets.
    roots = ("Source", "Shaders", "Config", "Content/UnwrittenLands", "Content/WayfinderViews")
    expected = set(sp.check_output(
        ["git", "ls-files", "-z", "--", *roots], env=env, text=True
    ).strip("\0").split("\0"))
    # Private local skeleton bindings are content-addressed by the reviewed
    # revision. Do not allow an older worker to mix bindings with a new job.
    if sp.run(["git", "cat-file", "-e", sha + ":Tools/LocalOutfit.py"]).returncode == 0:
        import LocalOutfit
        manifest = sp.check_output(["git", "show", sha + ":Tools/LocalOutfit.py"])
        if Path(LocalOutfit.__file__).read_bytes().replace(b"\r\n", b"\n") != manifest:
            raise RuntimeError("Local outfit manifest differs from the queued revision")
        expected.update(LocalOutfit.install(Path(__file__).resolve().parents[1], SRC))
    for folder in roots:
        for path in (SRC / folder).rglob("*"):
            Retention.regular(path)
            if path.is_file() and path.relative_to(SRC).as_posix() not in expected:
                raise RuntimeError("Untracked snapshot input: " + str(path))
    if D_ONLY:
        import SnapshotIncremental
        lfs_digests = {}
        for line in sp.check_output(["git", "lfs", "ls-files", "-l", sha], text=True).splitlines():
            digest, _, path = line.split(" ", 2)
            lfs_digests[path.encode("utf-8")] = digest
        SnapshotIncremental.checkout(SRC, env, lfs_digests)
    else:
        sp.run(["git", "checkout-index", "-af", "--prefix=" + SRC.as_posix() + "/"], env=env, check=True)
    if job.get("build_identity"):
        stamp = SRC / "Intermediate" / "GenesisBuild.h"
        stamp.parent.mkdir(exist_ok=True)
        Retention.regular(stamp.parent)
        if stamp.exists():
            Retention.regular(stamp)
        stamp.write_bytes(build_header(job).encode("ascii"))
    for line in sp.check_output(
        ["git", "lfs", "ls-files", "-l", sha], text=True
    ).splitlines():
        digest, _, path = line.split(" ", 2)
        if hashlib.sha256((SRC / path).read_bytes()).hexdigest() != digest:
            raise RuntimeError("LFS mismatch " + path)
    sp.run(
        [
            "pwsh.exe",
            "-NoProfile",
            "-File",
            str(SRC / "Tools/Setup.ps1"),
            "-Engine",
            str(UE),
        ],
        check=True,
    )
    if job.get("lantern_private"):
        manifest = sp.check_output(["git", "show", sha + ":Tools/LanternPrivate.py"])
        if Path(LanternPrivate.__file__).read_bytes().replace(b"\r\n", b"\n") != manifest:
            raise RuntimeError("Private Lantern staging module differs from queued revision")
        if workspace is None:LanternPrivate.install(ROOT,SRC,job["lantern_private"])
        else:LanternPrivate.install(ROOT,SRC,job["lantern_private"],ledger=workspace.ledger)
        LanternPrivate.configure_renderer(job, SRC)


def enqueue(summary, level, limitations, *, checkpoint=None):
    preflight()
    revision = sp.check_output(["git", "rev-parse", "HEAD"], text=True).strip()
    if checkpoint is not None:
        # An isolated game-target repair can land after development has moved on.
        # Only accept the full immutable commit, already integrated into Core.
        if (not re.fullmatch("[0-9a-f]{40}", checkpoint) or
                sp.check_output(["git", "cat-file", "-t", checkpoint]) != b"commit\n" or
                sp.run(["git", "merge-base", "--is-ancestor", checkpoint, revision]).returncode):
            raise ValueError("Expected an integrated Core commit")
        revision = checkpoint
    import LanternPrivate
    private_lantern = LanternPrivate.requested(ROOT)
    if private_lantern and (not D_ONLY or sp.run(["git","cat-file","-e",revision+":Tools/LanternPrivate.py"]).returncode):
        raise RuntimeError("Explicit D-focused Lantern content requires integrated private-stage support")
    with lock("registry"):
        existing = [load(p) for p in (LATEST, ACTIVE, PENDING) if p.exists()]
        for job in existing:
            if job["sha"] == revision and job["map"] == level and job.get("lantern_private") == private_lantern:
                return job["id"]
        seq = (
            max(
                [j["id"] for j in existing]
                + [int(f.stem.split("-")[0]) for f in LOG.glob("[0-9]*-request.json")]
            )
            + 1
        )
        job = dict(
            id=seq,
            sha=revision,
            build_identity=True,
            normal_snapshot_relative="Source",
            summary=summary,
            map=level,
            limitations=limitations,
            controls="Highwood.cmd uses a separate profile for Wildwood. C crouches, Space stands, Shift stands and sprints. Space jumps while grappling. Solo Windward F10 > Explore Verdant Valleys > First Valley > Walk into First Valley. Separate walking preview, no saves. F10 > Return to Windward > Leave First Valley. F10 > Survey a world > Walk the terrain in solo. WASD moves, arrows look, Space changes height, F visits the falls when offered, T finds a riverbank spruce where available, E switches between survey and character, V switches perspective on foot, O takes a photo, K saves a view, Esc returns. Visits are temporary and saved views are separate from journeys. F10 for Explore Verdant Valleys in solo (Verdant Cove, Birch Strand, Amber Bluff, Glacier Shelf, Tidal Sound, River Gorge, Wildwood, High Corrie, Wildwood Ridge, Wildwood Riverbank), Journal, Gestures, Wardrobe (third person, Page Up and Page Down for Appearance and Outfits, drag to turn and scroll to zoom, Apply Look commits the draft), Build, Settings and Keybinds. Settings > Developer shows the running build. On dry, open ground in solo Windward use F10 > Build, choose and press Enter, E to place or use, / cancels, K saves. 8 or Workshop > Ground rig starts placement. Choose a stand with arrows, aim at visible dry ground and press E. Walk up to operate or connect with E. The ground rig and its wires last for this visit. G opens gestures. F10 > Workshop opens the board. Choose Winch guide below Leave for a rechargeable electric hoist. Fit both limits with the load at the bed. Charge for about 75 seconds. Follow the 13 leads. Open both handles before reversing. Close V then U to lift, R then D to lower. On foot E fits a highlighted seat, E then E connects posts, / cancels. From a stopped Workshop choose Cable design. Select 1 for wire or 2 for cable. E or LMB lays points, tap a span to split, hold and drag to adjust slack, U finishes the run. Select an end with E. Use arrows for a core and E on another cable tip or field post. Aim at a third tip and use E to branch. U disconnects the selected core. Stow with slash. Aim at a laid line within 3.5 m to read it hands-free. Arrows change the selected core. Stop the drive to edit. Delete quotes the section, Enter removes it, Backspace keeps it. Shift+8 equips the cutter. Aim at a line and use E or LMB to split. For a direct field jumper use the cutter within 1.85 m. Slash stows. Drag RMB to orbit or MMB to pan. Scroll over the board to zoom, holding RMB if adjusting a part. Home resets the view. S fits a starter drive. R fits a belt to pulleys or a chain to sprockets. Pick two matching rims and Fit, or pick an occupied one and Cut. Mesh spur gears with other spur gears. Slide hubs along the shaft with Page Up or Page Down, or Alt + wheel. Hold Shift for fine steps. M toggles snap. Pick and place components from the tray. W selects wiring, choose two posts then Enter confirms. Wiring stays active for branches. With no endpoint pending, point at a device and press Delete to remove it with attached leads and belts. U restores the assembly. Tap C or click the wooden grip to start. Click the switch to toggle the lamp. Tap C again to brake. Esc cancels an active tool or exits when idle. F10 returns to walking. On foot, approach the front of the board and aim at the crank grip or switch for E. The wiring board lasts for this visit. On an idle board press F to refit the grapple. T tests the installed reel. O opens the plate. 1 selects a gear pair, 2 a drum and 3 a cord. Enter reviews, Enter again fits. T retries the same 2100 N pull. Esc returns to the bench. Exit with F10 and save with K. Solo on foot, 6 draws the winch. Stand still. Hold RMB for distance. Aim at a solid trunk at any height, rock, ground or fixed surface within line reach. Click LMB once to fire and pull. Click again to brake or resume. S lowers, 7 detaches and 6 stows after recall. A clear ledge can trigger a vault. On the Wildwood practice beam hold LMB to climb and W to step up. WASD, mouse, Space, V, Shift. Hold Left Alt for free look. Hold G to open Gestures, aim and release to choose. Esc cancels and Tab shows more. C toggles crouch on foot, B equips or stows the camera, RMB raises or lowers, F focuses (hold to lock), LMB takes a picture. With the finder raised, Page Up reviews the last picture and the wheel inspects its centre. O quick photo. H help, T sunset and Y wind (host), R rain (host), J local gusts, 0 graphics, P HUD. Solo K save, N new, L latest, F5 previous. Showcase 1-5 weather, 4 Tempest, comma crosswind view, period cycles cameras. After weather selection Y calms or restores the wind and brackets adjust speed.",
            engine="5.9.0-61469031",
            verdant=re.findall(r"^bValley(Rock|Plants|Spruce|Materials|Walk|Ledge|Roots|Forest|Banks|Meadow|Bedrock|Outcrop)=True\s*$",
                                sp.check_output(["git","show",revision+":Config/DefaultGame.ini"], text=True), re.M),
            # Test the ASCII token directly. Windows ANSI cannot decode every UTF-8 menu label.
            ridge=b"EWayfinderVisit::Ridge" in sp.check_output(
                ["git","show",revision+":Source/UnwrittenLands/UI/WayfinderMenu.cpp"]),
            corrie=b"EWayfinderVisit::Corrie" in sp.check_output(
                ["git","show",revision+":Source/UnwrittenLands/UI/WayfinderMenu.cpp"]),
            riverbank=b"EWayfinderVisit::Riverbank" in sp.check_output(
                ["git","show",revision+":Source/UnwrittenLands/UI/WayfinderMenu.cpp"]),
            wildwood=b"EWayfinderVisit::Wildwood" in sp.check_output(
                ["git","show",revision+":Source/UnwrittenLands/UI/WayfinderMenu.cpp"]),
            uplands=b"EWayfinderVisit::Gorge" in sp.check_output(
                ["git","show",revision+":Source/UnwrittenLands/UI/WayfinderMenu.cpp"]),
            valleys=b"EFieldPage::Valleys" in sp.check_output(
                ["git","show",revision+":Source/UnwrittenLands/UI/WayfinderMenu.cpp"]),
            cape_velocity=True,
            live_creator=True, valley_gallery=True, woodland_banks=True, tether_trial=True, reel_refit=True,
            resident_rabbit=b"Wildlife/Brush/BrushRabbit.uasset" in sp.check_output(
                ["git","ls-tree","-r","--name-only",revision,"Content/UnwrittenLands/Wildlife/Brush"]),
            resident_pine=b"Wildlife/Pine/PineSquirrel.uasset" in sp.check_output(
                ["git","ls-tree","-r","--name-only",revision,"Content/UnwrittenLands/Wildlife/Pine"]),
            coastal_stag=b"Wildlife/Coastal/DA_CoastalStag.uasset" in sp.check_output(
                ["git","ls-tree","-r","--name-only",revision,"Content/UnwrittenLands/Wildlife/Coastal"]),
            woodland_bower=True,
            woodland_branches=True,
            wildwood_palmate=True,
            highwood=all(sp.check_output(["git","ls-tree","--name-only",revision,
                "Content/UnwrittenLands/Verdant/Arbor/SM_Highwood_"+kind+".uasset"])
                for kind in ("Vault","Spire")),
            woodland_midstory=True,
            woodland_prepared=True,
            woodland_nursery=True,
            woodland_boughs=True,
            woodland_sunleaf=True,
            woodland_brushwood=True,
            woodland_brush=bool(re.search(r"^bWoodlandBrush=True\s*$",
                                sp.check_output(["git","show",revision+":Config/DefaultGame.ini"], text=True), re.M)),
            cove_art=re.findall(r"^bCove(Crowns|Fracture|Variety)=True\s*$",
                                sp.check_output(["git","show",revision+":Config/DefaultGame.ini"], text=True), re.M),
            dependencies="Setup.ps1 ThirdPersonBP and High packs + tracked LFS + LocalOutfit bindings + Wren hair + Discovery default + Wildlife default + Windward banks",
            cove=level.endswith("/L_Windward") and "Aesthetica/Escarpment" in
                sp.check_output(["git","show",revision+":Config/DefaultGame.ini"], text=True),
            storageProfile="D-focused" if D_ONLY else "standard",
            estimatedCBytes=DStorageProfile.estimates(D_ONLY)[0],
            estimatedDBytes=DStorageProfile.estimates(D_ONLY)[1],
            target="Win64 Development",
        )
        if sp.run(["git","cat-file","-e",revision+":Source/UnwrittenLands/Kestrel/KestrelPractice.cpp"]).returncode==0:
            job["controls"] += " Solo F3 equips or stows Sparrow glider on foot (also G > Field actions); press F4 (default; Settings > Keybinds > Glider) or LMB to arm before jumping, deploy or fold; W/S articulate flaps, hold S near ground to flare, A/D bank. Settings > Glider mouse steering optionally follows mouse yaw/pitch; look up to flare. Material history workshop: inspect an individual twig and weave a basket with exact lineage. Practice only, no persistent inventory/save changes."
        if D_ONLY and sp.run(["git","cat-file","-e",revision+":Tools/PracticeQualification.py"]).returncode==0:
            job["practice_gate"]=True
            if sp.run(["git","cat-file","-e",revision+":Tests/Kestrel/StallRecovery.cpp"]).returncode==0:
                job["stall_witness_gate"]=True
            if os.environ.get("UNWRITTEN_LIVING_AIR_DIAGNOSTICS")=="1" and sp.run(["git","cat-file","-e",revision+":Tools/LivingAirQualification.py"]).returncode==0:
                job["living_air_diagnostics"]=True
                selected=os.environ.get("UNWRITTEN_LIVING_AIR_DIAGNOSTIC_MODES","")
                if selected:
                    from LivingAirQualification import diagnostic_modes
                    job["living_air_diagnostic_modes"]=list(diagnostic_modes({"living_air_diagnostic_modes":selected.split(",")}))
        if os.environ.get("UNWRITTEN_LANTERN_TEST_PREVIEW")=="1":
            if not D_ONLY or not private_lantern:
                raise RuntimeError("Private D-only Lantern comparison preview required")
            job["lantern_test_preview"]=True
            if os.environ.get("UNWRITTEN_LANTERN_OWNER_V7_PREVIEW")=="1":
                from OrganicFloorAdmission import preview_receipt_sha
                required_receipt=preview_receipt_sha()
                if private_lantern.get("receipt_sha256")!=required_receipt or not private_lantern.get("ground_sm5_sampler") or not private_lantern.get("aspen_trial") or private_lantern.get("native_alder_trial"):
                    raise RuntimeError("Exact owner-requested V7 comparison preview only")
                job["owner_v7_roster_preview"]=True

        if not job.get("lantern_test_preview"):
            from EditorFlightQualification import admission,source_has_plan
            stable=load(LATEST).get("sha")
            required,changed=admission(stable,revision,explicit=os.environ.get("UNWRITTEN_EDITOR_FLIGHT_GATE")=="1")
            if required:
                if not D_ONLY or not job.get("practice_gate"):
                    raise RuntimeError("Flight-relevant release requires D-only early real flight qualification")
                if not source_has_plan(revision):
                    raise RuntimeError("Exact revision lacks required native stall/swoop flight probes")
                job["editor_flight_gate"]=True
                job["editor_artisan_gate"]=True
                job["editor_flight_baseline_sha"]=stable
                job["editor_flight_changed_paths"]=list(changed)
        if private_lantern:
            job["lantern_private"]=private_lantern
            if sp.run(["git","cat-file","-e",revision+":Tools/GroundContactQualification.py"]).returncode==0:
                if os.environ.get("UNWRITTEN_GROUND_CONTACT_WITNESS")=="1" or not job.get("lantern_test_preview"):
                    job["ground_contact_witness"]=True
                if not job.get("lantern_test_preview"):
                    if not job.get("editor_flight_gate"):
                        raise RuntimeError("Native Lantern contact qualification requires the exact early editor identity")
                    job["editor_ground_gate"]=True
                    if sp.run(["git","cat-file","-e",revision+":Tools/LanternLightingQualification.py"]).returncode==0:
                        job["editor_lighting_gate"]=True
                    if private_lantern.get("alder_wind_derived") is True:
                        if sp.run(["git","cat-file","-e",revision+":Tools/LanternWindQualification.py"]).returncode!=0:
                            raise RuntimeError("Rooted Alder material candidate requires exact native species wind proof")
                        job["editor_wind_gate"]=True
                    elif os.environ.get("UNWRITTEN_EDITOR_WIND_GATE")=="1":
                        raise RuntimeError("Requested rooted Alder wind proof needs exact approved private derivative")
            if private_lantern.get("aspen_trial") and not job.get("owner_v7_roster_preview") and (job.get("lantern_test_preview") or not all(job.get(k) for k in ("editor_flight_gate","editor_ground_gate","editor_wind_gate","editor_lighting_gate"))):
                raise RuntimeError("Aspen trial needs all exact early native qualification gates; preview bypass prohibited")
            if private_lantern.get("aspen_trial") and not job.get("owner_v7_roster_preview"):job["editor_entry_gate"]=True
            job["estimatedDBytes"]+=3*private_lantern["bytes"]
            job["dependencies"]+=" + exact private Lantern Hollow palette receipt"
            job["controls"]+=" Solo F10 > Explore Verdant Valleys > Wildwood - Lantern Hollow (comparison only, no save, Return to Windward). Lantern Hollow is the independent art reference."
        if PENDING.exists():
            write(LOG / f"{seq:03}-superseded.json", load(PENDING))
        write(LOG / f"{seq:03}-request.json", job)
        write(PENDING, job)
        return seq


def player_window():
    while playing():
        print("Yielding to play session", flush=True)
        time.sleep(60)


def protected_request(job, oldest):
    return dict(id=job["id"], sha=job["sha"], protected=oldest, reason="slot-local Saved")


def defer_protected(job, known):
    oldest = Retention.protected_oldest(ROOT, known)
    if oldest is None:
        return False
    write(LOG / f"{job['id']:03}-protected.json", protected_request(job, oldest))
    print("Packaging deferred. Protected Saved directory in", oldest,
          "pending request", job["id"], flush=True)
    return True


def review_during_deferral():
    """Only under both worker and registry locks. A runnable request always wins."""
    if ACTIVE.exists():
        return False
    try:
        job = load(PENDING)
        seq = job["id"]
        if type(seq) is not int or seq <= 0:
            return False
        path = LOG / f"{seq:03}-protected.json"
        Retention.regular(path)
        known = Retention.inventory(ROOT)
        oldest = Retention.protected_oldest(ROOT, known)
        return (oldest is not None and seq > max(known)
                and load(LOG / f"{seq:03}-request.json") == job
                and load(path) == protected_request(job, oldest))
    except (OSError, ValueError, KeyError, TypeError, RuntimeError):
        return False


def recover_editor(job, expected):
    """One explicit low-parallelism recovery of a failed editor phase."""
    key = f"{job['id']:03}"
    slot = SLOTS / str(job["id"])
    retry = LOG / (key + "-Editor-serial.log")
    with lock("registry"):
        for path in (ROOT, SLOTS, LOG, slot, slot / "receipt.json", ACTIVE):
            Retention.regular(path)
        if (expected != (job["id"], job["sha"]) or load(ACTIVE) != job or
                load(LOG / (key + "-request.json")) != job or load(slot / "receipt.json") != job or
                load(LATEST)["id"] >= job["id"] or len(list(SLOTS.iterdir())) > 4 or
                {p.name for p in slot.iterdir()} != {"receipt.json"} or
                not (LOG / (key + "-Editor.log")).is_file() or
                any((LOG / (key + suffix)).exists() for suffix in
                    ("-Editor-serial.log", "-Game.log", "-UAT.log", "-verified.json"))):
            raise RuntimeError("Expected a single interrupted editor build before staging")
    preflight()
    player_window()
    snapshot(job)
    run([UE / "Engine/Build/BatchFiles/Build.bat", "UnwrittenLandsEditor",
         "Win64", "Development", f"-Project={SRC / 'UnwrittenLands.uproject'}",
         "-MaxParallelActions=1", "-NoUBA", "-NoHotReloadFromIDE"], retry)


def retire_editor_compile_failure(job,error):
    """Retire only a known terminal editor compiler failure, before anything was staged.

    The caller owns the worker lock. Unknown/interrupted phases, busy play,
    unexpected slot data, and mismatched identity remain for reconciliation.
    """
    seq=job["id"]
    key=f"{seq:03}"
    slot=SLOTS/str(seq)
    expected=LOG/(key+"-Editor.log")
    if not D_ONLY or error.code!=6 or error.log!=expected:return False
    try:
        data=expected.read_text(encoding="utf8",errors="replace")
    except OSError:
        return False
    if not ("Result: Failed (OtherCompilationError)" in data and re.search(r"\berror C\d+:",data)):return False
    preflight()
    with lock("registry"):
        try:
            for path in (ROOT,SLOTS,LOG,slot,slot/"receipt.json",ACTIVE,expected):
                Retention.regular(path)
            if (type(seq) is not int or seq<=load(LATEST)["id"] or
                slot.resolve()!=ROOT.resolve()/"Slots"/str(seq) or
                load(ACTIVE)!=job or load(slot/"receipt.json")!=job or
                load(LOG/(key+"-request.json"))!=job or
                {p.name for p in slot.iterdir()}!={"receipt.json"} or
                any((LOG/(key+suffix)).exists() for suffix in
                    ("-Editor-serial.log","-Game.log","-UAT.log","-verified.json","-files.json","-failed.json","-result.json")) or
                playing() or list(ROOT.glob("lease-*"))):
                return False
        except (OSError,ValueError,KeyError,TypeError,RuntimeError):
            return False
        write(LOG/(key+"-files.json"),Retention.manifest(slot))
        write(LOG/(key+"-result.json"),{"result":"Terminal unstaged editor compiler failure","exit":error.code,"log":expected.name})
        Retention.release(ROOT,seq,playing,failed=True)
        Retention.release(ROOT,seq,playing,failed=True,dry_run=False)
        os.replace(ACTIVE,LOG/(key+"-failed.json"))
    print("Editor compiler failure, unstaged candidate retired",key,flush=True)
    return True


def retire_unstaged_cook_failure(job,error):
    """Release only a terminal UAT cook failure with an entirely unstaged slot.

    Worker lock is already owned. A partially staged build, any unresolved
    cleanup, active player, unknown failure, or altered receipt stays preserved.
    """
    seq=job["id"];key=f"{seq:03}";slot=SLOTS/str(seq)
    expected=LOG/(key+"-UAT.log")
    if not D_ONLY or error.code!=25 or error.log!=expected:return False
    try:
        data=expected.read_text(encoding="utf8",errors="replace")
    except OSError:
        return False
    if not ("LogCook: Error:" in data and "Cook failed." in data
            and "AutomationTool exiting with ExitCode=25 (Error_UnknownCookFailure)" in data
            and "BUILD FAILED" in data):return False
    preflight()
    with lock("registry"):
        try:
            for path in (ROOT,SLOTS,LOG,slot,slot/"receipt.json",ACTIVE,expected):
                Retention.regular(path)
            if (type(seq) is not int or seq<=load(LATEST)["id"] or
                slot.resolve()!=ROOT.resolve()/"Slots"/str(seq) or
                load(ACTIVE)!=job or load(slot/"receipt.json")!=job or
                load(LOG/(key+"-request.json"))!=job or
                {p.name for p in slot.iterdir()}!={"receipt.json"} or
                (ROOT/"lantern-private-installed.json").exists() or
                any((LOG/(key+suffix)).exists() for suffix in
                    ("-verified.json","-files.json","-failed.json","-result.json")) or
                playing() or list(ROOT.glob("lease-*"))):
                return False
        except (OSError,ValueError,KeyError,TypeError,RuntimeError):
            return False
        write(LOG/(key+"-files.json"),Retention.manifest(slot))
        write(LOG/(key+"-result.json"),{"result":"Terminal unstaged native cook failure","exit":error.code,"log":expected.name})
        Retention.release(ROOT,seq,playing,failed=True)
        Retention.release(ROOT,seq,playing,failed=True,dry_run=False)
        os.replace(ACTIVE,LOG/(key+"-failed.json"))
    print("Native cook failure, unstaged candidate retired",key,flush=True)
    return True


def retire_editor_flight_failure(job):
    """Release only an attested failed native editor flight, never staged or live data."""
    seq=job["id"];key=f"{seq:03}";slot=SLOTS/str(seq)
    gate=LOG/(key+"-editor-flight-gate.json")
    if not D_ONLY or job.get("editor_flight_gate") is not True or not gate.is_file():return False
    try:
        proof=load(gate)
        last=next(r for r in reversed(proof["results"]) if r.get("status")=="fail")
        native=Path(last["log"])
        if (proof.get("id")!=seq or proof.get("sha")!=job["sha"] or proof.get("runtime")!="editor_game"
                or proof.get("status")!="fail" or last.get("status")!="fail" or last.get("runtime")!="editor_game"
                or native.parent!=LOG or not native.name.startswith(key+"-Kestrel") or not native.is_file()
                or not matches_build(native.read_text(errors="replace"),job)):
            return False
    except (OSError,ValueError,KeyError,TypeError,IndexError,StopIteration):return False
    preflight()
    with lock("registry"):
        try:
            for path in (ROOT,SLOTS,LOG,slot,slot/"receipt.json",ACTIVE,gate,native):Retention.regular(path)
            if (type(seq) is not int or seq<=load(LATEST)["id"] or slot.resolve()!=ROOT.resolve()/"Slots"/str(seq)
                    or load(ACTIVE)!=job or load(slot/"receipt.json")!=job or load(LOG/(key+"-request.json"))!=job
                    or {p.name for p in slot.iterdir()}!={"receipt.json"} or (ROOT/"lantern-private-installed.json").exists()
                    or any((LOG/(key+suffix)).exists() for suffix in
                           ("-Game.log","-UAT.log","-verified.json","-files.json","-failed.json","-result.json"))
                    or playing() or list(ROOT.glob("lease-*"))):
                return False
        except (OSError,ValueError,KeyError,TypeError,RuntimeError):return False
        write(LOG/(key+"-files.json"),Retention.manifest(slot))
        write(LOG/(key+"-result.json"),{"result":"Terminal early native editor flight failure before cook",
            "gate":gate.name,"native":native.name,"failed_probe":last["name"],"exit":last.get("exit")})
        Retention.release(ROOT,seq,playing,failed=True)
        Retention.release(ROOT,seq,playing,failed=True,dry_run=False)
        os.replace(ACTIVE,LOG/(key+"-failed.json"))
    print("Failed early editor flight candidate retired; no package cooked",key,flush=True)
    return True


def retire_editor_ground_failure(job, category="ground"):
    if category not in ("ground","lighting","wind","entry","artisan"):return False
    seq=job["id"];key=f"{seq:03}";slot=SLOTS/str(seq)
    gate=LOG/(key+f"-editor-{category}-gate.json")
    if not D_ONLY or job.get(f"editor_{category}_gate") is not True or not gate.is_file():return False
    try:
        proof=load(gate)
        if (proof.get("id")!=seq or proof.get("sha")!=job["sha"] or proof.get("runtime")!="editor_game"
                or proof.get("status")!="FAIL"):return False
        native=[]
        for row in ([proof] if category in ("wind","entry") else proof.get("results",[])):
            if not row.get("log") or not row.get("log_sha256"):continue
            path=Path(row["log"])
            if path.parent!=LOG or not path.is_file() or not path.name.startswith(key+"-"):return False
            Retention.regular(path)
            with path.open("rb") as f:
                if hashlib.file_digest(f,"sha256").hexdigest()!=row["log_sha256"]:return False
            data=path.read_text(errors="replace")
            if not matches_build(data,job) or "LogExit: Exiting." not in data or "Fatal error" in data:return False
            native.append(path)
        if not native:return False
    except (OSError,ValueError,KeyError,TypeError,RuntimeError):return False
    preflight()
    with lock("registry"):
        try:
            for path in (ROOT,SLOTS,LOG,slot,slot/"receipt.json",ACTIVE,gate,*native):Retention.regular(path)
            if (type(seq) is not int or seq<=load(LATEST)["id"] or slot.resolve()!=ROOT.resolve()/"Slots"/str(seq)
                    or load(ACTIVE)!=job or load(slot/"receipt.json")!=job or load(LOG/(key+"-request.json"))!=job
                    or {p.name for p in slot.iterdir()}!={"receipt.json"} or (ROOT/"lantern-private-installed.json").exists()
                    or any((LOG/(key+suffix)).exists() for suffix in
                           ("-Game.log","-UAT.log","-verified.json","-files.json","-failed.json","-result.json"))
                    or playing() or list(ROOT.glob("lease-*"))):return False
        except (OSError,ValueError,KeyError,TypeError,RuntimeError):return False
        write(LOG/(key+"-files.json"),Retention.manifest(slot))
        write(LOG/(key+"-result.json"),{"result":f"Terminal early native editor {category} failure before cook","gate":gate.name,"native":[x.name for x in native]})
        Retention.release(ROOT,seq,playing,failed=True)
        Retention.release(ROOT,seq,playing,failed=True,dry_run=False)
        os.replace(ACTIVE,LOG/(key+"-failed.json"))
    print(f"Failed early editor {category} candidate retired; no package cooked",key,flush=True)
    return True


class EditorArtisanRejected(RuntimeError):
    pass


class EditorFlightRejected(RuntimeError):
    pass


class EditorGroundRejected(RuntimeError):
    pass


class EditorLightingRejected(RuntimeError):
    pass


class EditorWindRejected(RuntimeError):
    pass

class EditorEntryRejected(RuntimeError):
    pass


def worker(resume=False, *, interrupted_editor=None):
    if interrupted_editor is not None and not resume:
        raise ValueError("Editor recovery requires the active job")
    with contextlib.ExitStack() as held:
        # A short Core, character or UI test may hold the shared Unreal
        # window at dispatch. Keep the durable request alive until admission.
        # A running packager consumes that same request in its existing loop.
        while True:
            try:
                held.enter_context(lock("worker"))
                break
            except PermissionError:
                if not PENDING.exists() or ACTIVE.exists() or resume:
                    return
                time.sleep(5)
                preflight()
        if resume:
            job = load(ACTIVE)
            if load(SLOTS / str(job["id"]) / "receipt.json") != job:
                raise RuntimeError("Unknown slot")
            if interrupted_editor is not None:
                recover_editor(job, interrupted_editor)
            cook(job, serial=interrupted_editor is not None)
        while PENDING.exists() and not ACTIVE.exists():
            preflight()
            player_window()
            with lock("registry"):
                known = Retention.inventory(ROOT)
                job = load(PENDING)
                seq = job["id"]
                slot = SLOTS / str(seq)
                if type(seq) is not int or seq <= load(LATEST)["id"] or slot.exists():
                    raise ValueError("Refusing invalid reservation")
                if defer_protected(job, known):
                    return
            # Prepare the complete exact source while the worker lock is held,
            # before sacrificing an old verified build or reserving an active
            # slot. No long filesystem work under the registry lock.
            try:
                snapshot(job)
            except Exception as error:
                write(LOG/f"{seq:03}-snapshot-blocked-{time.time_ns()}.json",dict(id=seq,sha=job["sha"],source=str(SRC),reason=str(error),retention_unchanged=True,reservation_created=False))
                raise
            preflight()
            player_window()
            with lock("registry"):
                if not PENDING.exists() or load(PENDING)!=job or ACTIVE.exists():
                    print("Prepared source request changed; preserving pending state",seq,flush=True)
                    continue
                known=Retention.inventory(ROOT)
                if slot.exists() or seq<=load(LATEST)["id"]:
                    raise ValueError("Reservation changed during source preparation")
                if defer_protected(job,known):return
                if len(known) == 4:
                    print(
                        "Oldest verified",
                        Retention.release(ROOT, min(known), playing),
                        flush=True,
                    )
                    Retention.release(ROOT, min(known), playing, dry_run=False)
                    preflight()
                os.replace(PENDING, ACTIVE)
                slot.mkdir()
                write(slot / "receipt.json", job)
            key = f"{seq:03}"
            project = SRC / "UnwrittenLands.uproject"
            build = UE / "Engine/Build/BatchFiles"
            try:
                run(
                    [
                        build / "Build.bat",
                        "UnwrittenLandsEditor",
                        "Win64",
                        "Development",
                        f"-Project={project}",
                        "-MaxParallelActions=2",
                        "-NoHotReloadFromIDE",
                    ],
                    LOG / (key + "-Editor.log"),
                )
            except PhaseFailed as error:
                if job.get("lantern_private"):
                    import LanternPrivate
                    LanternPrivate.cleanup(ROOT,SRC)
                retire_editor_compile_failure(job,error)
                raise
            cook(job)


def cook(job, *, serial=False):
    import LanternPrivate
    try:
        try:
            if job.get("lantern_private"):
                LanternPrivate.ensure(ROOT,SRC,job["lantern_private"])
                LanternPrivate.configure_renderer(job,SRC)
            return _cook(job,serial=serial)
        finally:
            if job.get("lantern_private"):
                LanternPrivate.cleanup(ROOT,SRC)
    except EditorArtisanRejected:
        retire_editor_ground_failure(job,"artisan")
        raise
    except EditorFlightRejected:
        retire_editor_flight_failure(job)
        raise
    except EditorGroundRejected:
        retire_editor_ground_failure(job)
        raise
    except EditorLightingRejected:
        retire_editor_ground_failure(job,"lighting")
        raise
    except EditorWindRejected:
        retire_editor_ground_failure(job,"wind")
        raise
    except EditorEntryRejected:
        retire_editor_ground_failure(job,"entry")
        raise
    except PhaseFailed as error:
        retire_unstaged_cook_failure(job,error)
        raise


def clean_blocked_native(job,proof):
    """A terminated exact native diagnostic can leave an evidence gap.

    A clean exit allows independent probes, never publication or retirement
    on BLOCKED alone. An uncertain process/identity/lease remains a hard stop.
    """
    try:
        if (proof.get("status")!="BLOCKED" or proof.get("runtime")!="editor_game"
                or proof.get("id")!=job["id"] or proof.get("sha")!=job["sha"]):return False
        row=proof["results"][-1] if proof.get("results") else proof
        if row.get("status")!="BLOCKED" or row.get("exit")!=0:return False
        path=Path(row["log"])
        if path.parent.resolve()!=LOG.resolve() or not path.name.startswith(f"{job['id']:03}-"):return False
        Retention.regular(path)
        data=path.read_text(errors="replace")
        if row.get("log_sha256"):
            with path.open("rb") as f:
                if hashlib.file_digest(f,"sha256").hexdigest()!=row["log_sha256"]:return False
        return matches_build(data,job) and "LogExit: Exiting." in data and "Fatal error" not in data and "Unhandled Exception" not in data
    except (OSError,ValueError,KeyError,TypeError,IndexError,RuntimeError):return False

def _cook(job, *, serial=False):
    import LanternPrivate
    key = f"{job['id']:03}"
    slot = SLOTS / str(job["id"])
    project = SRC / "UnwrittenLands.uproject"
    build = UE / "Engine/Build/BatchFiles"
    if (slot / "Windows").exists():
        raise RuntimeError("Slot is already staged")
    player_window()
    if job.get("editor_entry_gate"):
        import LanternWindQualification
        while True:
            entry=LanternWindQualification.qualify_editor(job,sys.modules[__name__],entry_only=True)
            if not isinstance(entry,dict):raise RuntimeError("Invalid native trial entry verdict")
            write(LOG/(key+"-editor-entry-gate.json"),entry)
            if entry.get("status")=="YIELDED":
                player_window()
                continue
            if entry.get("status")=="FAIL":
                write(LOG/(key+"-editor-dependent-skips.json"),{"id":job["id"],"sha":job["sha"],"reason":"Actual native trial entry failed; no candidate environment to qualify","not_run":["flight","wind","ground","lighting"],"publication_authority":False})
                raise EditorEntryRejected("TERMINAL actual trial entry failure; no dependent native gates or UAT run")
            if entry.get("status")!="PASS":raise RuntimeError("Actual trial entry evidence blocked or uncertain; no dependent probes or UAT")
            break
    if job.get("editor_artisan_gate"):
        import EditorFlightQualification
        while True:
            artisan=EditorFlightQualification.qualify_artisan(job,sys.modules[__name__])
            if artisan=="YIELDED":
                player_window()
                continue
            if artisan!="PASS":
                raise EditorArtisanRejected("TERMINAL early editor Artisan qualification failed; UAT not started")
            break
    flight_passed=True
    if job.get("editor_flight_gate"):
        import EditorFlightQualification
        while True:
            passed=EditorFlightQualification.qualify(job,sys.modules[__name__])
            if passed is not None:
                flight_passed=passed is True
                break
            print("Early editor native flight yielded; waiting for player, then retrying fresh profiles.",flush=True)
            player_window()
    # Collect the independent wind witness before ground/lighting can block on their evidence paths.
    deferred_blocks=[]
    wind_result="PASS"
    if job.get("editor_wind_gate"):
        import LanternWindQualification
        while True:
            wind=LanternWindQualification.qualify_editor(job,sys.modules[__name__])
            if not isinstance(wind,dict):raise RuntimeError("Invalid early wind verdict")
            write(LOG/(key+"-editor-wind-gate.json"),wind)
            status=wind.get("status")
            if status=="YIELDED":
                player_window()
                continue
            if status not in ("PASS","FAIL"):
                if not clean_blocked_native(job,wind):raise RuntimeError("Early editor wind evidence blocked or ambiguous; UAT not started")
                player_window();preflight()
                deferred_blocks.append("wind")
            wind_result=status
            break
    ground_result="PASS"
    if job.get("editor_ground_gate"):
        import GroundContactQualification
        while True:
            ground=GroundContactQualification.qualify_editor(job,sys.modules[__name__])
            status=ground.get("status") if isinstance(ground,dict) else ground
            if status=="YIELDED":
                player_window()
                continue
            if status not in ("PASS","FAIL"):
                if not clean_blocked_native(job,ground):raise RuntimeError("Early editor ground evidence blocked or ambiguous; UAT not started")
                player_window();preflight()
                deferred_blocks.append("ground")
            ground_result=status
            break
    lighting_result="PASS"
    if job.get("editor_lighting_gate"):
        import LanternLightingQualification
        while True:
            lighting=LanternLightingQualification.qualify_editor(job,sys.modules[__name__])
            if not isinstance(lighting,dict):raise RuntimeError("Invalid early lighting verdict")
            write(LOG/(key+"-editor-lighting-gate.json"),lighting)
            status=lighting.get("status")
            if status=="YIELDED":
                player_window()
                continue
            if status not in ("PASS","FAIL"):
                if not clean_blocked_native(job,lighting):raise RuntimeError("Early editor lighting evidence blocked or ambiguous; UAT not started")
                player_window();preflight()
                deferred_blocks.append("lighting")
            lighting_result=status
            break
    # Gather independent actual-runtime verdicts in one early cycle.
    # A genuine failure in either prevents Game target compilation and cooking.
    if not flight_passed:
        raise EditorFlightRejected("TERMINAL early editor flight qualification failed; exact receipt preserved; UAT not started")
    if ground_result=="FAIL":
        raise EditorGroundRejected("TERMINAL early editor ground qualification failed; exact receipt preserved; UAT not started")
    if lighting_result=="FAIL":
        raise EditorLightingRejected("TERMINAL early editor lighting qualification failed; exact receipt preserved; UAT not started")
    if wind_result=="FAIL":
        raise EditorWindRejected("TERMINAL early editor wind qualification failed; exact receipt preserved; UAT not started")
    if deferred_blocks:
        raise RuntimeError("Independent clean native evidence blocked: "+", ".join(deferred_blocks)+"; UAT not started")
    run(
        [
            build / "Build.bat",
            "UnwrittenLands",
            "Win64",
            "Development",
            f"-Project={project}",
            *(["-MaxParallelActions=1", "-NoUBA"] if serial else ["-MaxParallelActions=2"]),
            "-NoHotReloadFromIDE",
        ],
        LOG / (key + "-Game.log"),
    )
    player_window()
    run(
        [
            build / "RunUAT.bat",
            "BuildCookRun",
            f"-project={project}",
            "-noP4",
            "-unattended",
            "-platform=Win64",
            "-clientconfig=Development",
            "-skipbuildeditor",
            "-skipbuild",
            "-cook",
            "-map=" + job["map"] + "+/Game/ThirdPerson/Lvl_ThirdPerson" + ("+"+LanternPrivate.REFERENCE_MAP if job.get("lantern_private") else ""),
            *LanternPrivate.cook_args(job,SRC),
            "-stage",
            "-pak",
            f"-stagingdirectory={slot}",
            "-utf8output",
            "-nocompileuat",
            "-UbtArgs=-MaxParallelActions=1" if serial else "-UbtArgs=-MaxParallelActions=2",
        ],
        LOG / (key + "-UAT.log"),
    )
    player_window()
    write(LOG / (key + "-files.json"), Retention.manifest(slot))
    try:
        if job.get("owner_v7_roster_preview"):
            cook_text=(LOG/(key+"-UAT.log")).read_text(errors="replace")
            if re.search(r"Failed to compile Material .*Default Material will be used in game|Cooking a material resource .*doesn.t have a valid ShaderMap|maximum ps_5_0 sampler register index",cook_text):
                raise SmokeFailed("Completed cook contains invalid material shader; rejected before gameplay")
        smoke(job)
    except SmokeFailed as error:
        # Only a completed test with a failed result permits cleanup. Preserve
        # interrupted stages and ambiguous state for operator reconciliation.
        preflight()
        with lock("registry"):
            write(LOG / (key + "-result.json"), {"result": str(error)})
            if load(ACTIVE) != job:
                raise RuntimeError("Candidate identity changed") from error
            Retention.release(ROOT, job["id"], playing, failed=True)
            Retention.release(ROOT, job["id"], playing, failed=True, dry_run=False)
            os.replace(ACTIVE, LOG / (key + "-failed.json"))
        print("Smoke failed, candidate retired", key, flush=True)


class SmokeFailed(RuntimeError):
    pass


def populated_coast(data, check_stream=False):
    # A component override can work in PIE while the cooked mesh itself still
    # references a material without its Nanite permutation. Check both paths.
    if re.search(r"LogMaterial: Warning: Material /Game/UnwrittenLands/.*?missing usage flag Nanite!", data):
        return False
    if re.search(r"LogMaterial: (?:Warning|Error): .*M_StoneGrass\b",data):
        return False
    # All stock Windward recipes from v3 onward require a rendered stream.
    # User-generated islands may legitimately have no downhill outlet.
    if check_stream and re.search(r"GENESIS_ISLAND digest=(?:65c76b9b|6670f321|84252641|84a44bd3) ",data):
        if not re.search(r"GENESIS_CREEK length_m=[1-9][\d.]* vertices=[1-9]\d* tris=[1-9]\d* ",data):
            return False
        if re.search(r"LogMaterial: (?:Warning|Error): .*MI?_(?:Rill|Estuary|Riverbed|Alluvium|Loam|StreamDeposits|CreekWake|CreekStreamers|CreekGlints|CreekStorm|CreekRain|CreekDrift|CreekFacets|RiverSurf|RiverOutlet|StoneDetail)",data):
            return False
    def layer(mesh):
        return bool(re.search(rf"GENESIS_GROVE SM_{mesh} count=[1-9]\d* ",data))
    meadow = re.search(r"GENESIS_MEADOW eye=[-\d]+/[-\d]+ tiles=[1-9]\d* batches=[1-9]\d* patches=[1-9]\d*\b",data)
    return layer("(?:Boulder|BoulderFit)") and layer("(?:Spruce|Fir|FirRange|FirNanite)") and (
        layer("(?:Grass|Marram)") or bool(meadow))


def wildlife_required(job):
    return job["map"].endswith("/L_Windward") and "Wildlife default" in job.get("dependencies", "")


def wildlife_visible(data):
    """Require an authority survey followed by local presentation on the stock route."""
    surveys = list(re.finditer(r"WILDS_SURVEY groups=(\d+)\b", data))
    if len(surveys) != 1 or int(surveys[0][1]) == 0:
        return False
    sites = re.findall(r"WILDS_SITE kind=(\d+)\b", data)
    if len(sites) != int(surveys[0][1]):
        return False
    if "GENESIS_ISLAND digest=84a44bd3 " in data and not set("012345").issubset(sites):
        return False
    return bool(re.search(r"WILDS_VIEW [^\r\n]*\bsubmitted=[1-9]\d*\b[^\r\n]*\bsubjects=[1-9]\d*\b",
                          data[surveys[0].end():])
                and not re.search(r"WILDS_POOL [^\r\n]*\binvalid=[1-9]", data))


def windward_banks(data):
    """Require the actual cooked ground and active river on the reference island."""
    if "GENESIS_ISLAND digest=84a44bd3 " not in data:
        return False
    return all((
        "LANDSCAPE layer mixed=0 stock_visible=1 physical=1 trunks=7666 reef=0 bodies=0" in data,
        re.search(r"LANDSCAPE ready trees=7666 total=[1-9]\d* groups=[1-9]\d* fog=[1-6] ",data),
        all("LANDSCAPE batch="+name+" instances=" in data for name in
            ("Fern","Sorrel","Yarrow","Fescue","Sedge","Reed","Shale","Wrack")),
        "LANDSCAPE stock fallback" not in data,
        "LANDSCAPE missing" not in data,
        "GENESIS_RAPIDS active=1 unit=1.8000 drift=1.0000" in data,
        "GENESIS_BASIN area_m2=5424.00" in data,
        "GENESIS_DISCHARGE rate_m3_s=0.39502 sections=685" in data,
    ))


def verdant_ready(data, layers):
    """Check the features promised by this snapshot on the ordinary Windward launch."""
    if re.search(r"VERDANT material pair missing|Failed to compile Material|"
                 r"default material will be used|ARBOR V02 end=fallback|LANDSCAPE herb material unavailable", data, re.I):
        return False
    if "LANDSCAPE beach variants=6" not in data:
        return False
    for name in ("Crook", "Splitwood", "Brushwood", "SlateFans", "Washstones", "QuartzChips"):
        if not re.search(rf"LANDSCAPE batch={name} instances=[1-9]\d* ", data):
            return False
    for group, names in enumerate(("Yarrow Fireweed Bilberry Sapling Reed",
                                   "Oat Fescue Sedge Lyme", "Fern Sorrel"), 1):
        for name in names.split():
            if not re.search(rf"LANDSCAPE herb={name} class={group} material=MID_M_HerbWind(?:_\d+)?\b", data):
                return False
    required = {"Walk":{"Plants"}, "Banks":{"Walk"}, "Meadow":{"Walk"}, "Roots":{"Spruce"}, "Forest":{"Roots"},
                "Ledge":{"Rock"}, "Bedrock":{"Materials"}, "Outcrop":{"Rock","Bedrock"}}
    if any(not required.get(name,set()).issubset(layers) for name in layers):
        return False
    if "Ledge" in layers and "Outcrop" in layers:
        return False
    checks = {
        "Walk": r"VERDANT_WALK phase=5 state=6 retained=\d+ proposed=([1-9]\d*) checked=\1 offered=\1 ids=[0-9a-f]{16} ",
        "Ledge": r"VERDANT_LEDGE material=MI_Ledge\b",
        "Rock": r"TERRA V05 digest=84a44bd3 exclusions=\d+ verts=[1-9]\d* tris=[1-9]\d*",
        "Plants": r"VERDANT_GROVE state=6 proposed=[1-9]\d* offered=[1-9]\d* accepted=1",
        "Spruce": r"ARBOR V02 READY control=0 total=7666 digest=84a44bd3",
        "Materials": r"VERDANT_SURFACES rock=MI_Gneiss soil=MI_Duff",
        "Bedrock": r"VERDANT_SURFACES rock=MI_Gneiss soil=MI_Bedrock\b",
        "Outcrop": r"VERDANT_LEDGE material=MI_Outcrop\b",
        "Banks": r"VERDANT_BANKS withheld=0 offered=21 channel=21 dry_rim=168\b",
        "Meadow": r"VERDANT_MEADOW withheld=0 offered=59\b",
        "Roots": r"ARBOR V02 selected=46 ",
    }
    if "Bedrock" in layers:
        checks["Materials"] = checks["Bedrock"]
    if "Walk" in layers:
        count,ids = {
            (False,False):(216,"d4249be093f4ba08"),
            (True,False):(237,"2cd7db2742090b2f"),
            (False,True):(275,"33949a0facb6637f"),
            (True,True):(296,"8a792f54428d106e"),
        }["Banks" in layers, "Meadow" in layers]
        checks["Walk"] = (rf"VERDANT_WALK phase=5 state=6 retained=\d+ proposed={count} "
                          rf"checked={count} offered={count} ids={ids} ")
        checks["Plants"] = checks["Walk"]
    if "Spruce" in layers:
        generation = "D" if "Roots" in layers else "C"
        counts=(17,18,11,7620)
        if "Forest" in layers:
            counts=(3227,2353,917,1169)
            checks["Roots"]=r"ARBOR V02 selected=6497 "
            checks["Forest"]=r"ARBOR V02 end=travel visible=1 samples=[1-9]\d* stock=1\b"
        for i,(form,count) in enumerate(zip(("Spire","Gale","Break"),counts)):
            if f"ARBOR V02 split={i} mesh=SM_RedSpruce{generation}_{form} instances={count} " not in data:
                return False
        if f"ARBOR V02 split=3 mesh=SM_FirNanite instances={counts[3]} " not in data:
            return False
    return all(key in checks and re.search(checks[key], data) for key in layers)


# Keep each geography frozen independently. Input navigates the real list.
# Use immutable planting IDs across targets. Float pose hashes differ between
# Development Editor and Win64, so exact pose replays stay within a target.
VALLEYS = {
    "Cove": ("13780f7c", 129673, 63505, 130, 595, "0.51519", 5395, 3896,
             28, 23, 872, 8, "2a6aa01eb9609e6a"),
    "Birch": ("d18624af", 131757, 65585, 129, 590, "0.56370", 5186, 4136,
              48, 41, 761, 6, "73aab1c448ce0a5d"),
    "Bluff": ("0aeba0a3", 125583, 59409, 137, 630, "0.38030", 5117, 3662,
              26, 24, 776, 5, "75e8bfa4b82b13aa"),
    "Shelf": ("1d843395", 135485, 69297, 162, 755, "0.38703", 5953, 4270,
              55, 48, 1010, 16, "a9003f56c38e9b49"),
    "Sound": ("bf9257ba", 127321, 61153, 127, 565, "0.10670", 3476, 2358,
              45, 31, 700, 5, "dc5f0f852d7265f8"),
    "Gorge": ("88e632a1", 129001, 62817, 155, 725, "0.47647", 5915, 4440,
              70, 62, 934, 20, "3769caf02939f0a5"),
}

# Menu order, excluding the initially focused Cancel row.
UPLAND_MODELS = ("101 SM_RedSpruceD_Spire", "201 SM_SugarMaple_Whip", "202 SM_SugarMapleCove_Vault",
                 "202 SM_Broadleaf_Bower", "202 SM_Broadleaf_HighFork", "203 SM_SugarMaple_Reach",
                 "203 SM_Broadleaf_Fan", "301 SM_PaperBirch_Switch", "302 SM_PaperBirch_Lantern",
                 "302 SM_Broadleaf_Pillar", "302 SM_Broadleaf_Arch")
UPLAND_COUNTS = {"Shelf": (8,0,7,4,5,3,4,7,8,7,2), "Sound": (11,3,2,1,2,0,1,11,5,5,4),
                 "Gorge": (8,1,2,8,10,1,1,7,16,7,9)}


def brush_ready(data):
    # The smoke mixer is disabled. Require the four cooked clips and the
    # exact uploaded field here. Audible contact is a separate walking test.
    chosen=re.findall(r"UNDERBRUSH selected=(\d+) digest=(\w+) drawable=(\d+) all=\d+ shape=(\d+) index=(\d+) pins=(\d+) clips=(\d+)",data)
    grids=re.findall(r"UNDERBRUSH grid=(\d+) snapshot=([0-9a-f]{16})\b",data)
    fields=re.findall(r"WILDWOOD_LITTER building=1 digest=([0-9a-f]{8}) snapshot=([0-9a-f]{16})\b",data)
    return (len(fields)==1 and chosen==[("1",fields[0][0],"1","1","4","1","4")]
            and grids==[("1",fields[0][1])] and int(fields[0][1],16)!=0)


def bower_ready(data):
    """Match both displayed shrub groups to their original placement records."""
    if re.findall(r"WOODLAND_BOWER models=(\d+)\b",data)!=["4"]:
        return False
    expected=[]
    for layer,slots in (("YOUNG",(17,18,19,20)),("COLONY",(34,40,41,42))):
        for code,(name,slot) in enumerate(zip(("Bluehill","Garnet","Greywand","HazelFan"),slots),521):
            rows=re.findall(rf"WILDWOOD_{layer} code={code} form=Copse_{name} total=([1-9]\d*) class=1\b",data)
            if len(rows)!=1:
                return False
            expected.append((str(code),"SM_Bower_"+name,str(slot),rows[0]))
    actual=re.findall(r"WOODLAND_COPSE_MESH code=(\d+) mesh=(\w+) slot=(\d+) count=(\d+)\b",data)
    return data.count("WOODLAND_COPSE_MESH ")==8 and sorted(actual)==sorted(expected)


# Display-only saplings consume spare space after all original layers.
# These signatures use ordered ID and species. No editor-only site trials.
MIDSTORY = {
    "Wildwood": (182, 36, 44, "bda509262bc5c533"),
    "Corrie": (145, 36, 40, "fc4cf35578cb3763"),
    "Ridge": (208, 39, 29, "a79cbd693881f0de"),
}


def midstory_ready(data, place):
    fir, hemlock, birch, ids = MIDSTORY[place]
    count = fir + hemlock + birch
    planned = (f"WOODLAND_MIDSTORY ready=1 count={count} fir={fir} hemlock={hemlock} "
               f"birch={birch} ids={ids} ")
    shown = f"WOODLAND_YOUNG_READY extra={count} groups=3 "
    return (data.count("WOODLAND_MIDSTORY ") == data.count(planned) == 1 and
            data.count("WOODLAND_YOUNG_READY ") == data.count(shown) == 1 and
            "WOODLAND_EARLY " not in data and "WOODLAND_FIRST " not in data and
            0 <= data.find("WILDWOOD_BRAKES proposed=") < data.index(planned) < data.index(shown))


# Frozen first-visit order. Preserve older jobs that predate the four mesh batches.
NURSERY = {
    "Wildwood": (1452, 482, 1132, 778, 1275, 3393, "d350b4ec057a5a73", 4038),
    "Corrie": (1057, 688, 995, 875, 233, 2616, "9ca9e86102d7968b", 3064),
    "Ridge": (1045, 503, 966, 705, 396, 2350, "865b2d476e87dfc1", 2925),
}


def nursery_ready(data, place):
    patches, fir, birch, pine, beech, remote, ids, candidates = NURSERY[place]
    plants = (f"WOODLAND_NURSERY patches={patches} fir={fir} birch={birch} pine={pine} "
              f"beech={beech} remote={remote} ids={ids} candidates={candidates} worker_ms=")
    done = "WOODLAND_NURSERY_READY complete=1 "
    return (midstory_ready(data, place) and
            data.count("WOODLAND_NURSERY ") == data.count(plants) == 1 and
            data.count("WOODLAND_NURSERY_READY ") == data.count(done) == 1 and
            data.index("WOODLAND_YOUNG_READY ") < data.index(plants) < data.index(done))


def brushwood_ready(data):
    # Solo mixed forests must display the two broadleaf alternatives, use the
    # gust material and complete preparation before the owner's placement pass.
    for key, pattern in (("UNDERBRUSH_SWAY", r"active=1"),
                         ("WOODLAND_BRUSHWOOD", r"active=1 groups=2"),
                         ("WOODLAND_OFFERS", r"candidates=[1-9]\d* worker_ms=\d+\.\d+")):
        if data.count(key+" ") != 1 or not re.search(key+" "+pattern+r"\r?$", data, re.M):
            return False
    return (data.index("UNDERBRUSH_SWAY ") < data.index("WOODLAND_OFFERS ") <
            data.find("WOODLAND_MIDSTORY ready=1 ") < data.index("WOODLAND_BRUSHWOOD ") <
            data.find("WOODLAND_NURSERY_READY complete=1 "))


def daylight_leaves(data):
    return (data.count("WOODLAND_SUN ") == 1 and
            re.search(r"WOODLAND_SUN warmth=0\.86 day_K=4900 key_K=4565\r?$", data, re.M) is not None and
            "WOODLAND_BOUGHS active=1 spruce=3 maple=5 birch=3 sunleaf=1" in data and moving_boughs(data))


def moving_boughs(data):
    return (data.count("WOODLAND_BOUGHS ") == 1 and
            re.search(r"WOODLAND_BOUGHS active=1 spruce=3 maple=5 birch=3(?: sunleaf=[01])?\r?$", data, re.M) is not None)


def prepared_woodland(data):
    planned = "WOODLAND_PLAN ready=1 complete=1 "
    first = "WOODLAND_REVEAL first=0 "
    return (data.count("WOODLAND_PLAN ") == data.count(planned) == 1 and
            data.count(first) == 1 and
            data.index(planned) < data.index(first) < data.find("WILDWOOD_BRAKES proposed="))


def smoke_cove(key, slot, art=(), place="Cove", brush=False, bower=False, branches=False,
               midstory=False, prepared=False, nursery=False, boughs=False, brushwood=False, sunleaf=False, gallery=False, banks=False, *, stag=False, pine=False, rabbit=False, prior=None, palmate=False, highwood=False):
    # Same front door and Slate keyboard input as the editor proof, fresh
    # per-build save root. Never force the new terrain or wildlife via flags.
    frames = (252,254,256,259,262,264) if place=="Wildwood" or place in UPLAND_COUNTS else (255,260)
    if place=="Corrie":
        frames=(251,253,255,257,259,261,263)
    if place=="Ridge":
        frames=(251,253,255,257,259,261,263,264)
    if place=="Riverbank":
        frames=(251,253,255,257,259,261,262,263,264)
    more = "".join(f"{frame}:Genesis.BookRoute Down," for frame in frames[:(*VALLEYS,"Wildwood","Corrie","Ridge","Riverbank").index(place)])
    profile = ROOT / "Tests" / ("BookRoute-" + place + key)
    log = LOG / (key + "-" + place + "Smoke.log")
    if prior is None and (profile.exists() or log.exists()):
        raise RuntimeError("Cove proof requires a fresh profile and log")
    # Keep the selector open for another five seconds before taking the
    # gallery shot. Travel cancels pending reads. Preserve all later intervals
    # and still require the exact nine attached images in the receipt.
    keys = ("205:Genesis.BookRoute Down,215:Genesis.BookRoute Down,230:Genesis.BookRoute Frame,"
            "250:Genesis.BookRoute Enter,265:Genesis.BookRoute Down,399:Genesis.BookRoute Frame,"
            "410:Genesis.BookRoute Enter,510:Genesis.BookRoute Frame,528:Genesis.BookRoute Enter,"
            "940:Shot,951:Input.+key W,977:Shot,1002:Input.+key V,1003:Input.-key V,1006:Shot,"
            "1027:Shot,1048:Shot,1069:Shot,1090:Shot,1111:Shot,1132:Shot,1153:Shot,1174:Shot,"
            "1195:Shot,1218:Input.-key W,1240:Shot,1320:Input.+key K,1321:Input.-key K")
    keys = keys.replace("265:Genesis.BookRoute Down,", more + "265:Genesis.BookRoute Down,")
    old = os.environ.get("UNWRITTEN_REVIEW_ROOT")
    os.environ["UNWRITTEN_REVIEW_ROOT"] = str(ROOT)
    try:
        run_smoke([slot / "Windows/UnwrittenLands.exe", "-unattended", "-RenderOffscreen", "-NoSound",
             "-BookRoute", "-CoveMenuReview", "-WaymarkTest", "-SaveToUserDir", f"-UserDir={profile}",
             *(["-HighwoodOne"] if highwood and place=="Wildwood" else []),
             "-WildsAudit", "-ReachAudit", "-ReachVerify", "-Windowed", "-ForceRes", "-ResX=1280",
             "-ResY=720", "-Deterministic", "-fps=24", "-seconds=59", "-NoIni", f"-abslog={log}",
             "-ExecCmds=CsvProfile FRAMES=1370", "-LogCmds=LogCharacterMovement VeryVerbose",
             "-csvExecCmds=" + keys], LOG / (key + "-" + place + "Process.log"), prior=prior)
    finally:
        if old is None:
            os.environ.pop("UNWRITTEN_REVIEW_ROOT", None)
        else:
            os.environ["UNWRITTEN_REVIEW_ROOT"] = old
    data = log.read_text(errors="replace")
    if highwood and place=="Wildwood":
        groups = re.findall(r"HIGHWOOD_GROUP key=(\d+) n=(\d+)",data)
        ready = re.search(r"HIGHWOOD_READY revision=1 tops=(\d+) base=8594\b",data)
        if (not ready or len(groups)!=8 or len(set(k for k,n in groups))!=8 or
                sum(int(n) for k,n in groups)!=int(ready[1]) or not 3000<int(ready[1])<4200):
            raise SmokeFailed("Missing Highwood registration, pointer unchanged")
    if rabbit and place=="Wildwood" and not rabbit_ready(data):
        raise SmokeFailed("Wildwood native rabbit missing, pointer unchanged")
    if pine and place=="Wildwood" and not pine_ready(data):
        raise SmokeFailed("Wildwood native pine squirrels missing, pointer unchanged")
    if stag and place=="Wildwood" and not coastal_stag_ready(data):
        raise SmokeFailed("Wildwood loaded no verified solo stag, pointer unchanged")
    if brush and place in ("Wildwood","Corrie","Ridge") and not brush_ready(data):
        raise SmokeFailed(f"{place} underbrush, canopy or step clips incomplete, pointer unchanged")
    if bower and place in ("Wildwood","Corrie","Ridge") and not bower_ready(data):
        raise SmokeFailed(f"{place} mixed shrub meshes incomplete, pointer unchanged")
    if brushwood and place in NURSERY and not brushwood_ready(data):
        raise SmokeFailed(f"{place} missing broadleaf models, gust response or sapling preparation")
    if sunleaf and place in NURSERY and not daylight_leaves(data):
        raise SmokeFailed(f"Unverified woodland daylight or leaf materials in {place}")
    if boughs and place in NURSERY and not moving_boughs(data):
        raise SmokeFailed(f"{place} canopy wind materials incomplete, pointer unchanged")
    if nursery and place in NURSERY and not nursery_ready(data, place):
        raise SmokeFailed(f"{place} incomplete young tree groups, pointer unchanged")
    if prepared and place in MIDSTORY and not prepared_woodland(data):
        raise SmokeFailed(f"{place} woodland plan incomplete, pointer unchanged")
    if midstory and place in MIDSTORY and not midstory_ready(data, place):
        raise SmokeFailed(f"{place} middle canopy incomplete, pointer unchanged")
    if palmate and place in MIXED_STANDS and not vault_ready(data,place):
        raise SmokeFailed(f"{place} incorrect hillside Vault or leaf attachment, pointer unchanged")
    if branches and place in MIXED_STANDS and not (maple_ready(data,place) and lower_ready(data)):
        raise SmokeFailed(f"{place} hillside maple or juvenile group incomplete, pointer unchanged")
    if gallery and sorted(re.findall(r"WAYFINDER_VALLEY_PLATE index=(\d+)",data)) != list("123456789"):
        raise SmokeFailed(f"{place} destination gallery incomplete, pointer unchanged")
    if banks and place in ("Wildwood","Corrie","Ridge") and not bank_ready(data,place):
        raise SmokeFailed(f"{place} incomplete riverbank growth, pointer unchanged")
    if place=="Riverbank":
        riverbank_restore(key,slot,profile,data)
    elif not valley_ready(data, place, art):
        raise SmokeFailed(f"{place} journey incomplete, pointer unchanged")
    if len(list((profile / "Saved/SaveGames").glob("Probe_*.sav"))) != 2 or list(slot.rglob("Saved")):
        raise SmokeFailed(f"{place} save isolation failed, pointer unchanged")


def rabbit_ready(data):
    visit=data.partition("VALLEY_GENESIS recipe=8 digest=845b1ddb ")[2]
    return re.search(r"WILDS_BRUSH_RABBIT member=2670579147 body=/Game/UnwrittenLands/Wildlife/Brush/"
                     r"BrushRabbit\.BrushRabbit bones=27 faces=3228 collision=0\b", visit) is not None


def pine_ready(data):
    visit=data.partition("VALLEY_GENESIS recipe=8")[2]
    shown=re.findall(r"WILDS_CLIMBER member=(\d+) body=/Game/UnwrittenLands/Wildlife/Pine/"
                     r"PineSquirrel\.PineSquirrel bones=43 faces=4128 collision=0\b", visit)
    return {"998347490","644628634"} <= set(shown)


def coastal_stag_ready(data):
    # The ordinary Wildwood approach must actually render the reviewed
    # herd leader. Neither an asset in the cook nor the legacy herd suffices.
    visit=data.partition("VALLEY_GENESIS recipe=8")[2]
    rows=re.findall(r"WILDS_COASTAL world=([A-Fa-f0-9]{32}) key=277067188 member=2830876376 "
                    r"t=([0-9.]+) preview=0 lod=([01]) faces=(\d+) ", visit)
    return (len(rows)>=24 and len({row[0] for row in rows})==1 and
            all((lod,faces) in {("0","45998"),("1","10498")} for _,_,lod,faces in rows) and
            "WILDS_STAG_STREAM event=ready" in visit and
            "WILDS_STAG member=2830876376 active=1 " in visit and
            "WILDS_HOOF member=2830876376 " in visit)


def riverbank_receipt(data, restored):
    # Do not transfer the original stand's light or pose stamps to another forest.
    if re.search(r"Fatal error|Ensure condition|Failed to compile Material|: Error:|end=fallback|handled=0",data):
        raise SmokeFailed("Riverbank visit failed")
    expected = [] if restored else ["Down","Down","Enter"]+["Down"]*10+["Enter","Enter"]
    if re.findall(r"GENESIS_BOOK key=(\w+) handled=1",data)!=expected:
        raise SmokeFailed("Riverbank menu path changed")
    marks=re.findall(r"VALLEY_RETURN action=(\w+) version=8 id=([A-F0-9]{32}) digest=845b1ddb x=([-\d.]+) y=([-\d.]+)",data)
    if not marks or len(marks)!=data.count("VALLEY_RETURN action=") or not int(marks[0][1],16):
        raise SmokeFailed("Riverbank waymark missing")
    world=marks[0][1]
    if not restored and (len(marks)!=3 or marks[:2]!=[("saved",world,"0.000","0.000"),("visited",world,"0.000","0.000")] or
                         marks[-1][:2]!=("saved",world) or float(marks[-1][2])<100):
        raise SmokeFailed("Riverbank walk or save missing")
    for marker in ("Log file closed,", "VALLEY_GENESIS recipe=8", "VERDANT_ARRIVAL placed=1 fallback=0",
                   "WOODLAND_RIVER proposal=108 mature_inside13=46,40 ",
                   "WILDWOOD_FOREST digest=845b1ddb trees=9030 bodies=8702 outside=8690 groups=13 ids=c3ac4f2452d0c2f1 ",
                   "WOODLAND_SEATS total=9030 missing=0", "WILDWOOD_CANOPY parents=9030 ",
                   "WOODLAND_BANK complete=1 stations=101 candidates=23 alder=2 willow=10 ",
                   f"WOODLAND_INPUT id={world} restore={int(restored)} "):
        if data.count(marker)!=1:
            raise SmokeFailed("Missing or repeated Riverbank evidence "+marker)
    sites=re.findall(r"WOODLAND_RIVER_SITE id=(\d+) (.+)",data)
    if len(sites)!=108 or len(dict(sites))!=108 or "GENESIS_NOTICE Wildwood Riverbank" not in data:
        raise SmokeFailed("Riverbank edition missing")
    return marks,sites


def riverbank_restore(key,slot,profile,data):
    marks,sites=riverbank_receipt(data,False)
    before=riverbank_saves(profile)
    log=LOG/(key+"-RiverbankReturn.log")
    if len(before)!=2 or log.exists():
        raise SmokeFailed("Riverbank needs its own two marks and a fresh return")
    preflight()
    old=os.environ.get("UNWRITTEN_REVIEW_ROOT")
    os.environ["UNWRITTEN_REVIEW_ROOT"]=str(ROOT)
    try:
        run_smoke([slot/"Windows/UnwrittenLands.exe","-unattended","-RenderOffscreen","-NoSound",
                   "-BookRoute","-CoveMenuReview","-WayfinderSkipFront","-WaymarkTest","-SaveToUserDir",
                   f"-UserDir={profile}","-Windowed","-ForceRes","-ResX=1280","-ResY=720","-Deterministic",
                   "-fps=24","-seconds=59","-NoIni",f"-abslog={log}","-ExecCmds=CsvProfile FRAMES=1370",
                   "-csvExecCmds=450:Shot,465:Input.+key L,466:Input.-key L,1320:Shot"],
                  LOG/(key+"-RiverbankReturnProcess.log"), restoring=before)
    finally:
        if old is None:
            os.environ.pop("UNWRITTEN_REVIEW_ROOT",None)
        else:
            os.environ["UNWRITTEN_REVIEW_ROOT"]=old
    again,rows=riverbank_receipt(log.read_text(errors="replace"),True)
    if again!=[("visited",*marks[-1][1:])] or rows!=sites or riverbank_saves(profile)!=before:
        raise SmokeFailed("Changed Riverbank forest, location or saves after restart")


def bank_ready(data, place):
    # One fresh arrival. Rebuild the ordered ID/form stamp from the actual
    # placements, not just the aggregate printed by the publication step.
    rows = list(re.finditer(r"WOODLAND_BANK_SITE id=(\d+) form=(312|313) xy=[-.\d]+,[-.\d]+ ", data))
    end = re.search(r"WOODLAND_BANK complete=1 stations=(\d+) candidates=(\d+) alder=(\d+) willow=(\d+) "
                    r"left=(\d+) right=(\d+) vetoes=(\d+) ids=([0-9a-f]{16}) frames=(\d+) ", data)
    nursery = data.find("WOODLAND_NURSERY_READY complete=1 ")
    if (not end or not rows or not 0 <= nursery < rows[0].start() < rows[-1].start() < end.start()
            or data.count("WOODLAND_BANK ") != 1 or data.count("WOODLAND_BANK_SITE ") != len(rows)):
        return False
    stations, candidates, alder, willow, left, right, vetoes = map(int,end.groups()[:7])
    seen, stamp, a, l = set(), 14695981039346656037, 0, 0
    for match in rows:
        key, form = map(int,match.groups())
        if key in seen or not 0 < key < 1 << 64:
            return False
        seen.add(key)
        a += form == 312
        l += (key & 4) == 0
        stamp = (((stamp ^ key) * 1099511628211 ^ form) * 1099511628211) & ((1 << 64)-1)
    return (stations > 0 and candidates >= len(rows) and min(left,right) > 0 and
            (a,len(rows)-a,l,len(rows)-l) == (alder,willow,left,right) and
            stamp == int(end[8],16) and 1 <= int(end[9]) <= 384 and
            (place != "Wildwood" or (stations,candidates,stamp,vetoes) == (101,80,0x2feaeb3106566ccb,0)))


def canopy_ready(data, place):
    # Keep the accepted parent rows and every expected model, including the
    # parents still visible after splitting. The order of meshes is immaterial.
    birch = place == "Birch"
    expected = {
        "101 SM_RedSpruceD_Spire": 12 if birch else 10,
        "202 SM_SugarMapleCove_Vault": 1 if birch else 2,
        "202 SM_Broadleaf_Bower": 1 if birch else 2,
        "202 SM_Broadleaf_HighFork": 4 if birch else 1,
        "203 SM_SugarMaple_Reach": 1,
        "301 SM_PaperBirch_Switch": 7 if birch else 2,
        "302 SM_PaperBirch_Lantern": 6 if birch else 2,
        "302 SM_Broadleaf_Pillar": 8 if birch else 2,
        "302 SM_Broadleaf_Arch": 8 if birch else 3,
    }
    if place == "Bluff":
        expected["203 SM_Broadleaf_Fan"] = 1
    if place in UPLAND_COUNTS:
        expected = {key: n for key, n in zip(UPLAND_MODELS, UPLAND_COUNTS[place]) if n}
    parents = re.findall(r"ARBOR A4 original=(\d+) poses=[a-f0-9]{8}\b", data)
    rows = re.findall(r"ARBOR V8 group=(\d+) mesh=(\w+) count=(\d+) poses=[a-f0-9]{8} build_ms=", data)
    return (place in ("Birch", "Bluff", *UPLAND_COUNTS) and parents == sorted({key[:3] for key in expected})
            and len(rows) == len(expected) == data.count("ARBOR V8 group=")
            and {f"{form} {mesh}": int(n) for form, mesh, n in rows} == expected)



# Signed generation-specific receipts. Occupancy IDs exclude floating pose
# variation, but the actual canopy texture must match its host build too.
BELTS = {
    "Wildwood": ("845b1ddb", 1608, 8922, 8594, 6268, "31ed407bb990c6e7",
                 "851f73f7317eaad4", "baa891c70bb35532", (16135,15395,120),
                 ((40517,33455,"98afb8ac6af7bcb1"), (589,490,"fd99116530bc3f5b"),
                  (903,842,"34db40fc8a91640d"), (13621,13246,"c69295bad123c90e"), (21614,21614,"32bdc112959fe5ad"))),
    "Corrie": ("996ef6ce", 1008, 6423, 6062, 4523, "152a9ba990d7c5c1",
               "3ecfacc81cbb832f", "7b15581a94e2dd85", (14223,13471,204),
               ((30695,25196,"05452df934396486"), (454,388,"d3729ddd54bc67dc"),
                (644,615,"f6b1f2a28c12bf9e"), (5584,5444,"7f22f21dcdced9db"), (11585,11579,"c89ad5ef69eb9f79"))),
    "Ridge": ("cdc194a5", 1446, 8094, 7701, 5634, "9df10d92daf25f0b",
              "996e4481b780bc72", "5c8b6d5d80692001", (15334,14618,122),
              ((37520,30680,"42612c30fd521a20"), (592,505,"39e9e9e4de3de068"),
               (769,731,"f8fb7add7e00aef6"), (7933,7731,"b47b50513fd3f20a"), (14764,14760,"f59bf41b13a172c6"))),
}


# Version two retains the terrain and all trunk anchors of version one.
# Changing a species rebuilds the litter map, habitat and plant cohorts.
HILL_FORMS=("Hillside_Spire","Hillwood_Mantle","Hillwood_Twin","Bankwood_Gale",
            "Bankwood_Vault","Bankwood_Reach","Bankwood_Lantern")
MIXED_STANDS={
    "Wildwood": ("2f28620e5b94821d","7a44f0a524e30890","37f8dcdcd38c090e",
                 (1327,1524,1468,426,955,305,263),
                 ((38886,32201,"eb451bc27edcead2"),(500,397,"aa1837dd13b2e3d6"),
                  (785,728,"a222e8937c2d2cb9"),(9537,9283,"8163ebc52ceb3ae0"),(21510,21510,"31c5a59ed3517b6f"))),
    "Corrie": ("bd81ec3a3c469280","e42f6a24afc9ca47","571c9137c5d5ffbd",
               (877,988,1027,412,135,55,1029),
               ((29902,24712,"3703779b22eb19ca"),(406,345,"3f1670f0fcf53a69"),
                (573,539,"f7a3fd2aba0188d8"),(4350,4230,"5695ed5ac4964fce"),(12853,12839,"f3fa72cde64f5667"))),
    "Ridge": ("0e1d287073a85e52","e9206c1404374d35","43a062d0fb23bdaa",
              (1063,1331,1065,1520,46,20,589),
              ((36081,29194,"03bd2e3880a455c4"),(487,400,"fa7070064d25df32"),
               (649,607,"49d2271495a8424a"),(8749,8425,"090c152340bdb702"),(18446,18437,"f4364d7e86970d67"))),
}


def lower_ready(visit):
    """Only Candle fir and Bow hemlock take the new shoots. Keep both controls."""
    expected=[]
    for layer,slots in (("YOUNG",(21,22,23,24)),("COLONY",(33,37,38,39))):
        names=("CandleFir","ShadeFir","BowHemlock","LayerHemlock")
        for code,(name,slot) in enumerate(zip(names,slots),441):
            rows=re.findall(rf"WILDWOOD_{layer} code={code} form=Underspray_{name} total=([1-9]\d*) class=1\b",visit)
            if len(rows)!=1:
                return False
            model="LowCrown" if code in (441,443) else "Underspray"
            expected.append((str(code),f"SM_{model}_{name}",str(slot),rows[0]))
    actual=re.findall(r"WOODLAND_LOWER code=(\d+) mesh=(\w+) slot=(\d+) count=(\d+)\b",visit)
    return visit.count("WOODLAND_LOWER ")==8 and sorted(actual)==sorted(expected)


def vault_ready(visit,place):
    expected="Palmate" if place=="Wildwood" else "Bankwood"
    count=MIXED_STANDS[place][3][4]
    models=re.findall(r"WILDWOOD_HILLSIDE mesh=SM_(\w+)_Vault count=(\d+)\b",visit)
    seats=re.findall(r"WOODLAND_SEATS total=(\d+) missing=(\d+)\b",visit)
    return models==[(expected,str(count))] and seats==[(str(BELTS[place][2]),"0")]


def maple_ready(visit,place):
    count=MIXED_STANDS[place][3][5]
    return re.findall(r"WILDWOOD_HILLSIDE mesh=SM_(\w+)_Reach count=(\d+)\b",visit)==[("Scaffold",str(count))]


def dense_ready(visit, *, windows=False, corrie=False, ridge=False, competition=False):
    place="Ridge" if ridge else "Corrie" if corrie else "Wildwood"
    key,old,n,bodies,hills,ids,editor,game,floor,layers=BELTS[place]
    wide="WILDWOOD_DISPLAY generation=8" in visit
    mixed=wide or "WILDWOOD_DISPLAY generation=7" in visit
    profile=(hills,)
    if mixed:
        ids,editor,game,profile,layers=MIXED_STANDS[place]
    models=re.findall(r"WILDWOOD_HILLSIDE mesh=SM_(\w+) count=(\d+)\b",visit)
    names=("Canopy_Pennon","Canopy_Drape","Canopy_Saddle")
    if competition:
        if windows or corrie or ridge or not wide or re.findall(r"WOODLAND_COMPETITION active=(\d+)",visit)!=["1"]:
            return False
        names=tuple(name.replace("Canopy_","Competition_") for name in names)
    elif "WOODLAND_COMPETITION active=1" in visit:
        return False
    hillsides=names+HILL_FORMS[3:] if wide else HILL_FORMS
    # Keep archived generation 8 evidence readable. The new package smoke
    # additionally requires the correct model per valley in vault_ready.
    if wide and place=="Wildwood" and vault_ready(visit,place):
        hillsides=tuple("Palmate_Vault" if name=="Bankwood_Vault" else name for name in hillsides)
    if wide and maple_ready(visit,place):
        hillsides=tuple("Scaffold_Reach" if name=="Bankwood_Reach" else name for name in hillsides)
    if wide:
        if re.findall(r"WOODLAND_SEATS total=(\d+) missing=(\d+)",visit)!=[(str(n),"0")]:
            return False
        if re.findall(r"WOODLAND_REVEAL first=(\d+) end=(\d+) count=(\d+)",visit)!=[
                (str(i),str(j),str(layer[1])) for (i,j),layer in
                zip(((0,17),(17,21),(21,25),(29,33),(33,43)),layers)]:
            return False
    if sum(profile)!=hills or sorted(models)!=sorted((m,str(c)) for m,c in zip(hillsides,profile)):
        return False
    snapshot=game if windows else editor
    roots,outer,spikes=floor
    if any(visit.count(marker)!=1 for marker in (
            f"WILDWOOD_BELT version={2 if mixed else 1} original={old} added={n-old} hillside={hills} bodies={bodies} ids={ids}",
            f"WILDWOOD_FOREST digest={key} trees={n} bodies={bodies} ",
            f"groups=13 ids={ids} ",
            f"WILDWOOD_FLOOR roots={roots} outside={outer} trunks={bodies} lupines={spikes} ",
            f"WILDWOOD_CANOPY parents={n} snapshot={snapshot} ",
            f"WILDWOOD_LITTER building=1 digest={key} snapshot={snapshot}",
            "WILDWOOD_LITTER bound=1 ", "WILDWOOD_WIND flex=1.000 materials=13 ",
            "WILDWOOD_VALE forms=18 moss=1 berries=1")):
        return False
    if re.search(r"WILDWOOD_\w+ .*(fallback|rejected)",visit):
        return False
    crowns=(329,354,332) if ridge else (222,221,226) if corrie else (399,396,388)
    if wide and re.findall(r"WOODLAND_CANOPY complete=(\d+) ordinary=(\d+) hillside=(\d+)",visit)!=[
            ("1",str(sum(crowns)),str(sum(profile[:3])))]:
        return False
    ordinary=names if wide else ("SpruceFlush_Spire","SpruceFlush_Drawn","SpruceFlush_Relay")
    if re.findall(r"WILDWOOD_CROWNS slot=(\d+) mesh=(\w+) count=(\d+)",visit)!=[
            (str(i),"SM_"+name,str(crowns[i])) for i,name in enumerate(ordinary)]:
        return False
    if (not moss_ready(visit,corrie=corrie,ridge=ridge) or visit.count("material=MI_Mulch ")!=1 or
        re.findall(r"WILDWOOD_FIELDS samples=(\d+) ms=[\d.]+ combined=1\b",visit)!=["131612" if corrie else "127987"]):
        return False
    scarps=(551,483,68) if ridge else (854,756,98) if corrie else (1200,1050,150)
    if re.findall(r"WILDWOOD_SCARPS accepted=(\d+) visible=(\d+) omitted=(\d+) groups=3 ",visit)!=[tuple(map(str,scarps))]:
        return False
    art=re.findall(r"WILDWOOD_ART approved=(SM_\w+) ",visit)
    shown=re.findall(r"WILDWOOD_FORM code=\d+ mesh=(SM_(?:Folia|RedSpruceLeader)_\w+) count=",visit)
    if len(set(art))!=11 or sorted(art)!=sorted(shown):
        return False
    counts=(239,136,185,171) if ridge else (218,150,117,130) if corrie else (301,201,181,159)
    if mixed:
        counts=(145,148,109,205) if ridge else (125,163,84,167) if corrie else (159,200,136,233)
    for i,name in enumerate(("CandleFir","ShadeFir","BowHemlock","LayerHemlock")):
        if visit.count(f"WILDWOOD_YOUNG code={441+i} form=Underspray_{name} total={counts[i]} class=1")!=1:
            return False
    # Accept variation in actual collision sweeps. Confirm every species
    # reached the outer woods, and none is confined to one distance band.
    surveys=re.findall(rf"WILDS_UNDERSTORY digest={key} parents={n} families=(\d+)/(\d+)/(\d+) "
                       r"refuges=(\d+)/(\d+)/(\d+) climbers=(\d+)/(\d+)/(\d+) probes=\d+ ",visit)
    if len(surveys)!=1 or visit.count("WILDS_UNDERSTORY ")!=1:
        return False
    for i in (0,3,6):
        near,middle,outer_band=map(int,surveys[0][i:i+3])
        if not outer_band or not near+middle:
            return False
    young=set(range(401,415))|{503,504,518}
    colony={441,521,503,504}
    if mixed:
        colony.update((442,443,444,522,523,524))
    if visit.count("WILDWOOD_COLONY ")!=len(colony):
        return False
    parts=(("REGROWTH","YOUNG",young),("COPSE","YOUNG",set(range(521,525))),
           ("EXTRA layer=Juvenile","YOUNG",set(range(441,445))),
           ("DRIFTS","SHADE",{414,503,504,518}),("BRAKES","COLONY",colony))
    for (label,kind,wanted),(draft,total,stamp) in zip(parts,layers):
        if visit.count(f"WILDWOOD_{label} proposed={draft} added={total} ids={stamp}")!=1:
            return False
        rows=[(int(k),int(m)) for k,m in re.findall(r"WILDWOOD_"+kind+r" code=(\d+) form=\w+ total=(\d+) class=\d",visit) if int(k) in wanted]
        if len(rows)!=len(wanted) or {k for k,m in rows if m}!=wanted or sum(m for k,m in rows)!=total:
            return False
    return True



def moss_ready(visit, *, corrie=False, ridge=False):
    """The same immutable ground grants have separate approved displays."""
    mats, worn = (610,1) if ridge else (474,1) if corrie else (453,2)
    full=bool(re.search(r"WILDWOOD_DISPLAY generation=[345678]\b",visit))
    dense=bool(re.search(r"WILDWOOD_DISPLAY generation=[678]\b",visit))
    if dense:
        mats=1416 if ridge else 1202 if corrie else 1368
    plants=[("SM_Lowbush_FeatherMat",str(mats),"0","0")]
    if dense:
        plants.append(("SM_Lowbush_WhortleFull","1163" if ridge else "1125" if corrie else "1220",
                       "65" if ridge else "35" if corrie else "76","1"))
    elif full:
        plants.append(("SM_Lowbush_WhortleFull","1739" if ridge else "1528" if corrie else "1887","100" if ridge else "48" if corrie else "120","1"))
    return (re.findall(r"WILDWOOD_VALE forms=(\d+) moss=(\d+) berries=(\d+)",visit)==[("18","1",str(int(full)))] and
            re.findall(r"WILDWOOD_LOWBUSH mesh=(\w+) count=(\d+) prefix=(\d+) class=(\d+)",visit)==
                plants and
            re.findall(r"WILDWOOD_TREAD cushions=(\d+)",visit)==[str(worn)])


def woodland_ready(arrival, *, windows=False, corrie=False, ridge=False):
    """Rendered inputs and all new groups for each solo woodland."""
    # Snapshot folds raw IEEE positions and scales. Keep separate exact
    # references from the original Windows 118 and standalone editor walks.
    snapshot="8f2d44726f3c417b" if windows else "f369b846551a948a"
    generations=re.findall(r"WILDWOOD_DISPLAY generation=(\w+)",arrival)
    if generations in (["6"],["7"],["8"]):
        return dense_ready(arrival,windows=windows,corrie=corrie,ridge=ridge)
    if generations not in (["2"],["3"],["4"],["5"]):
        return False
    generation="WILDWOOD_DISPLAY generation="+generations[0]
    if generations in (["3"],["4"],["5"]):
        shapes=re.findall(r"WILDWOOD_CROWNS slot=(\d+) mesh=(\w+) count=(\d+)",arrival)
        expected=(222,223,226) if ridge else (159,148,125) if corrie else (270,267,254)
        if shapes!=[(str(i),"SM_SpruceFlush_"+name,str(expected[i]))
                    for i,name in enumerate(("Spire","Drawn","Relay"))]:
            return False
        cover="MI_Mulch" if generations in (["4"],["5"]) else "MI_Swale"
        if generations in (["4"],["5"]):
            n="131612" if corrie else "127987"
            if re.findall(r"WILDWOOD_FIELDS samples=(\d+) ms=[\d.]+ combined=1\b",arrival)!=[n]:
                return False
        if not moss_ready(arrival,corrie=corrie,ridge=ridge) or arrival.count("material="+cover+" ")!=1:
            return False
    markers = (generation, "WILDWOOD_LITTER bound=1 ",
               "WILDWOOD_TREAD cushions=2", "WILDWOOD_FOREST digest=845b1ddb trees=1608 bodies=1541 outside=1566 groups=13 ids=6911f098e9386a2b",
               "WILDWOOD_FLOOR roots=17122 outside=16339 trunks=1541 lupines=665 ",
               "WILDWOOD_CANOPY parents=1608 snapshot="+snapshot,
               "WILDWOOD_LITTER building=1 digest=845b1ddb snapshot="+snapshot,
               "WILDWOOD_SCARPS accepted=1200 visible=1050 omitted=150 groups=3")
    if ridge:
        if corrie or generations not in (["3"],["4"],["5"]):
            return False
        snapshot="bd64c81665605191" if windows else "b9fac58170fe6347"
        markers=(generation,"WILDWOOD_LITTER bound=1 ",
                 "WILDWOOD_TREAD cushions=1",
                 "WILDWOOD_CANOPY parents=1446 snapshot="+snapshot,
                 "WILDWOOD_LITTER building=1 digest=cdc194a5 snapshot="+snapshot,
                 "WILDWOOD_FOREST digest=cdc194a5 trees=1446 bodies=1366 outside=1406 groups=13 ids=128116e085d8e493",
                 "WILDWOOD_FLOOR roots=16268 outside=15505 trunks=1366 lupines=627 faces=250566 patches=101",
                 "WILDWOOD_SCARPS accepted=551 visible=483 omitted=68 groups=3",
                 "WILDWOOD_REGROWTH proposed=7106 added=6464 ids=61e30bfaf0a332ea",
                 "WILDWOOD_COPSE proposed=332 added=312 ids=2f034c04d7e7e877")
    if corrie:
        # Lock the accepted, ordered populations across both builds. The raw
        # local canopy fingerprint must also match the exact upload source.
        signatures=re.findall(r"WILDWOOD_CANOPY parents=1008 snapshot=([a-f0-9]{16})\b",arrival)
        # The MSVC fast and precise replays reproduce both measured Wildwood
        # fingerprints. Reject any disagreement on the first Corrie smoke.
        if signatures!=["4f98c093d6fc181a" if windows else "620447cf45bbd9c4"]:
            return False
        markers=(generation,"WILDWOOD_LITTER bound=1 ",
                 "WILDWOOD_LITTER building=1 digest=996ef6ce snapshot="+signatures[0],
                 "WILDWOOD_TREAD cushions=1",
                 "WILDWOOD_FOREST digest=996ef6ce trees=1008 bodies=932 outside=834 groups=13 ids=b87cdc07da1d1bcb",
                 "WILDWOOD_FLOOR roots=14988 outside=14215 trunks=932 lupines=614 ",
                 "WILDWOOD_SCARPS accepted=854 visible=756 omitted=98 groups=3",
                 "WILDWOOD_REGROWTH proposed=5175 added=4674 ids=e70442f97960024f",
                 "WILDWOOD_COPSE proposed=225 added=206 ids=5cab9a77bdf3450f")
    if not all(arrival.count(key)==1 for key in markers) or re.search(r"WILDWOOD_\w+ (?:fallback|rejected)",arrival):
        return False
    rows=re.findall(r"WILDWOOD_YOUNG code=(\d+) form=(\w+) total=(\d+) class=(\d)\b",arrival)
    if len(rows)!=arrival.count("WILDWOOD_YOUNG "):
        return False
    if generations==["5"]:
        proposed,signature,counts=(
            (201,"3d21fe42f05b2e8b",(52,25,69,52)) if ridge else
            (146,"9df4eb3d10e1d4d7",(36,24,51,33)) if corrie else
            (208,"f2d44a499bf48a63",(53,32,66,50)))
        receipt=f"WILDWOOD_EXTRA layer=Juvenile proposed={proposed} added={sum(counts)} ids={signature}"
        if arrival.count("WILDWOOD_EXTRA ")!=1 or not re.search(receipt+r"\b",arrival):
            return False
        forms=("CandleFir","ShadeFir","BowHemlock","LayerHemlock")
        expected=[(str(441+i),"Underspray_"+name,str(counts[i]),"1") for i,name in enumerate(forms)]
        if [row for row in rows if 441<=int(row[0])<=444]!=expected:
            return False
        rows=[row for row in rows if not 441<=int(row[0])<=444]
    elif "WILDWOOD_EXTRA " in arrival:
        return False
    young=[(k,n) for k,_,n,_ in rows]
    wanted = set(range(401,415)) | {503,504,518} | set(range(521,525))
    if len(young)!=len(wanted) or {int(k) for k,n in young if int(n)>0}!=wanted:
        return False
    for name,brush in (("REGROWTH",False), ("COPSE",True)):
        rows=re.findall(r"WILDWOOD_"+name+r" proposed=(\d+) added=(\d+) ids=([0-9a-f]{16})",arrival)
        if len(rows)!=1 or int(rows[0][0])<int(rows[0][1]):
            return False
        if sum(int(n) for k,n in young if (int(k)>=521)==brush)!=int(rows[0][1]):
            return False
    art = re.findall(r"WILDWOOD_ART approved=(SM_\w+) ",arrival)
    shown = re.findall(r"WILDWOOD_FORM code=\d+ mesh=(SM_(?:Folia|RedSpruceLeader)_\w+) count=",arrival)
    return len(set(art))==11 and sorted(art)==sorted(shown)


def wildwood_receipt(visit, *, cover=True, vale=True, litter=False, drift=False, corrie=False, windows=False, study=None, ridge=False):
    """One freshly generated forest. Stop at departure for another world."""
    arrival = visit.split("CsvExecCommand : Input.+key N", 1)[0]
    if any(word in arrival for word in ("GENESIS_GROVE SM_Fir", "VALLEY_PILOT", "ARBOR V02 split=",
                                        "LANDSCAPE stock fallback", "VERDANT_GROVE state=")):
        return None
    surface="MI_Drift" if drift and litter else "MI_Litter" if litter else "MI_Catchment" if cover else "MI_Fracture"
    if re.search(r"WILDWOOD_DISPLAY generation=[345678]\b",arrival):
        if not (cover and vale and litter) or study is not None:
            return None
        surface="MI_Mulch" if re.search(r"WILDWOOD_DISPLAY generation=[45678]\b",arrival) else "MI_Swale"
    if study is not None:
        if windows or not (drift and litter) or study not in ("MI_Swale","MI_Mulch","MI_Understory","MI_Berm"):
            return None
        surface=study
    digest,producer,course,faces,rate,sections=("996ef6ce","54530110",154,261548,"0.51469" if windows else "0.51468",720) if corrie else (
        "845b1ddb","54530107",144,254330,"0.50555",675)
    dense=bool(re.search(r"WILDWOOD_DISPLAY generation=[678]\b",arrival))
    if dense and not ridge and not woodland_ready(arrival,windows=windows,corrie=corrie):
        return None
    # The same seed can identify two different catchments. Never admit a refined trial.
    if ridge:
        if corrie or "CORRIE_RELIEF" in arrival or study is not None:
            return None
        digest,producer="cdc194a5","54530116"
        if not woodland_ready(arrival,windows=windows,ridge=True):
            return None
        if not all(arrival.count(marker)==1 for marker in (
            "WILDWOOD_FOREST digest=cdc194a5 trees=8094 bodies=7701 " if dense else "WILDWOOD_FOREST digest=cdc194a5 trees=1446 bodies=1366 ",
            "groups=13 ids=0e1d287073a85e52 " if re.search(r"WILDWOOD_DISPLAY generation=[78]\b",arrival) else
            "groups=13 ids=9df10d92daf25f0b " if dense else "groups=13 ids=128116e085d8e493 ",
            "UPLANDS digest=cdc194a5 raw=52 fitted=144 ",
            "WILDWOOD_LITTER bound=1 ",
            "WILDWOOD_REGROWTH proposed=", "WILDWOOD_COPSE proposed=",
            "WILDWOOD_LOWBUSH mesh=SM_Lowbush_FeatherMat",
            "WILDWOOD_LOWBUSH mesh=SM_Lowbush_WhortleFull")):
            return None
        if re.search(r"WILDWOOD_\w+ (?:fallback|rejected)",arrival):
            return None
    # High Corrie has distinct MSVC fast (game) and precise (editor)
    # discharge fits on the same geography. Verify the full signed outlet too.
    if corrie:
        outlet="0.514687362" if windows else "0.514678275"
        if re.findall(r"UPLANDS digest=996ef6ce raw=56 fitted=154 [^\r\n]+ rocks=3 outlet=([.\d]+) residual=",arrival)!=[outlet]:
            return None
    required = (f"VALLEY_READY recipe=8 available=1 producer={producer} digest={digest}",
                f"UPLANDS digest={digest} ", f"GENESIS_DISCHARGE rate_m3_s={rate} sections={sections} ",
                "GENESIS_REACH prepared=1 verify=1 mismatches=0 ", "fields=1 sampled=",
                "VERDANT_SURFACES rock=MI_Gneiss soil=" + surface,
                f"WILDS_COVE digest={digest} recipe=8 fitted={course} ",
                "VERDANT_ARRIVAL placed=1 fallback=0 ", "LANDSCAPE ready trees=")
    if not all(marker in arrival for marker in required):
        return None
    mapped = re.findall(rf"VALLEY_MESH points=(\d+) faces={faces} fields=1 sampled=(\d+) stream={course} ", arrival)
    samples = re.findall(r"WILDWOOD_COVER sampled=(\d+) points=(\d+) material="+surface+r" ", arrival)
    points="131612" if corrie else "127987"
    if mapped != [(points,points)] or samples != (mapped if cover else []) or "WILDWOOD_COVER fallback" in arrival:
        return None
    forest = re.findall(r"WILDWOOD_FOREST digest="+digest+r" trees=(\d+) bodies=(\d+) outside=(\d+) groups=(\d+) ids=([0-9a-f]{16}) ", arrival)
    floor = re.findall(r"WILDWOOD_FLOOR roots=(\d+) outside=(\d+) trunks=(\d+) lupines=(\d+) faces=(\d+) patches=(\d+)", arrival)
    if len(forest)!=1 or len(floor)!=1:
        return None
    trees, bodies, far, groups = map(int, forest[0][:4])
    roots, outer, trunks, lupines, faces, patches = map(int, floor[0])
    forms = sorted(re.findall(r"WILDWOOD_FORM code=(\d+) mesh=(\w+) count=(\d+)", arrival))
    if not (0 < bodies == trunks <= trees and 0 < far <= trees and 0 < outer <= roots and
            0 < patches <= lupines <= roots and faces > lupines and groups == len(forms) == 13):
        return None
    if len({name for _,name,_ in forms})!=groups or any(int(n)<=0 for _,_,n in forms):
        return None
    hills=BELTS["Ridge" if ridge else "Corrie" if corrie else "Wildwood"][4] if dense else 0
    if hills+sum(int(n) for _,_,n in forms)!=trees or hills+sum(int(n) for code,_,n in forms if code not in ("201","301"))!=bodies:
        return None
    herbs = sorted(re.findall(r"WILDWOOD_HERB code=(\d+) form=(\w+) stems=(\d+) class=([123]) lod=4\b", arrival))
    if vale:
        if "WILDWOOD_VALE forms=18" not in arrival or not herbs:
            return None
        codes = set()
        for key, name, count, kind in herbs:
            code = int(key)
            if (code in codes or not 501<=code<=518 or int(count)<=0 or
                    int(kind)!=(3 if code<=504 else 1 if code<=510 else 2)):
                return None
            codes.add(code)
        if len(codes)!=18 or len({h[1] for h in herbs})!=18 or sum(int(h[2]) for h in herbs)>roots-lupines:
            return None
    elif herbs or "WILDWOOD_VALE forms=18" in arrival:
        return None
    return forest[0], floor[0], forms, herbs


def run_installed(data, corrie):
    n=65425 if corrie else 61809
    films=re.findall(r"WILDWOOD_RIVER ([^\r\n]+)",data)
    return films==[f"film=M_WhiteRun sampled={n} points={n} bytes={16*n}"]


def valley_ready(data, place, art):
    if place in ("Wildwood","Corrie","Ridge"):
        ridge=place=="Ridge"
        corrie=place=="Corrie"
        digest="cdc194a5" if ridge else "996ef6ce" if corrie else "845b1ddb"
        keys=["Down","Down","Enter"]+["Down"]*(9 if ridge else 8 if corrie else 7)+["Enter","Enter"]
        if re.findall(r"GENESIS_BOOK key=(\w+) handled=1",data)!=keys or data.count("VALLEY_GENESIS recipe=8")!=1:
            return False
        if "LogExit: Exiting." not in data or re.search(r"Fatal error|Ensure condition|Failed to compile Material|: Error:",data):
            return False
        visit=data.split("VALLEY_GENESIS recipe=8")[1]
        saves=re.findall(r"VALLEY_RETURN action=saved version=8 id=(\w+) digest="+digest+r" x=([\d.]+)",visit)
        return (len(saves)==2 and saves[0][0]==saves[1][0] and float(saves[1][1])>4500 and
                run_installed(visit,corrie) and visit.count("WILDWOOD_DISPLAY generation=8")==1 and
                (ridge or woodland_ready(visit,windows=True,corrie=corrie)) and moss_ready(visit,corrie=corrie,ridge=ridge) and
                wildwood_receipt(visit,litter=True,corrie=corrie,windows=True,ridge=ridge) is not None)
    (digest, points, vertices, reach, sections, rate, total, replaced,
     mixed, bodies, herbs, vault, ids) = VALLEYS[place]
    keys = ["Down", "Down", "Enter"] + ["Down"] * (list(VALLEYS).index(place) + 1) + ["Enter", "Enter"]
    if re.findall(r"GENESIS_BOOK key=(\w+) handled=1", data) != keys:
        return False
    if data.count("VALLEY_GENESIS recipe=8") != 1:
        return False
    if re.search(r"Fatal error|Ensure condition|end=fallback|Failed to compile Material|: Error:", data):
        return False
    data = data.split("VALLEY_GENESIS recipe=8")[1]
    variety = place != "Cove" and "Variety" in art and "Crowns" in art
    upland = place in UPLAND_COUNTS
    if upland and (not variety or "Fracture" not in art):
        return False
    groups = 5
    if variety:
        if not canopy_ready(data, place):
            return False
        groups = sum(bool(n) for n in UPLAND_COUNTS[place]) if upland else (9 if place == "Birch" else 10)
    elif "ARBOR A4 " in data or re.search(r"ARBOR V8 group=\d+ mesh=SM_Broadleaf_", data):
        return False
    producer = "54530104" if upland else "54530103"
    required = (f"VALLEY_READY recipe=8 available=1 producer={producer} digest={digest}",
                "VERDANT_SURFACES rock=MI_Gneiss soil=MI_" + ("Fracture" if "Fracture" in art else "Escarpment"),
                f"fields=1 sampled={points} ", f"GENESIS_DISCHARGE rate_m3_s={rate} sections={sections} ",
                f"GENESIS_REACH prepared=1 verify=1 mismatches=0 vertices={vertices} ",
                f"VERDANT_PILOT_PROOF ids={ids} ", f"VALLEY_PILOT proxies={bodies} herbs={herbs} ",
                f"ARBOR V02 selected={replaced} ", f"ARBOR V02 READY control=0 total={total} digest={digest}",
                f"ARBOR V8 READY total={mixed} groups={groups} skipped=0 digest={digest}",
                f"WILDS_COVE digest={digest} recipe=8 fitted={reach} ",
                "VERDANT_ARRIVAL placed=1 fallback=0 ", "LogExit: Exiting.")
    if upland:
        required += (f"UPLANDS digest={digest} ",)
    elif place != "Cove":
        required += (f"COVE_PASSAGE digest={digest} ",)
    if "Crowns" in art:
        required += ("ARBOR V8 shoots=M_RedSpruceCove form=101",)
        if not variety:
            required += (f"ARBOR V8 group=202 mesh=SM_SugarMapleCove_Vault count={vault} ",)
        if re.findall(r"ARBOR forest crown slot=(\d+) .*?trial=M_RedSpruceCove shorter=0",data)!=([] if upland else ["0","1","2"]):
            return False
    saves = re.findall(rf"VALLEY_RETURN action=saved version=8 id=(\w+) digest={digest} x=([\d.]+)", data)
    return (all(receipt in data for receipt in required) and len(saves) == 2 and
            saves[0][0] == saves[1][0] and float(saves[1][1]) > 4500)


def fitting_input():
    # Fresh profile, solo Windward. F10 reaches the HUD via PlayerInput.
    # Continue is disabled, so seven native focus changes reach Wardrobe.
    events = [(176, "Shot"), (190, "Input.+key F10"), (191, "Input.-key F10"), (210, "Shot")]
    events += [(216 + 4*i, "Down") for i in range(7)]
    events += [(244, "Shot"), (249, "Enter"), (270, "Shot"), (282, "PageUp"), (302, "Shot"),
               (313, "Right"), (317, "Enter"), (340, "Shot"), (348, "Escape"), (356, "Shot"),
               (363, "Gamepad_FaceButton_Right"), (375, "PageDown"), (382, "PageDown"),
               (393, "Shot"), (400, "Escape"), (408, "Right"), (413, "Enter"),
               (430, "Shot"), (439, "Escape"), (456, "Shot")]
    return ",".join(f"{frame}:" + (key if key.startswith("Input.") else "Genesis.PlayerInput "+key)
                    for frame, key in events)


def fitting_ready(data):
    if any(s in data for s in ("Wayfinder diagnostic WardrobeEntry", "Wayfinder fitting unavailable",
                               "Fatal error", "-BookRoute", "-IdentityReview", "-LegacyWardrobe")):
        return False
    for token in ("WAYFINDER_SELECTED Wardrobe", "FITTING_VIEW panel=1 slot=5", "Wayfinder opened SFitting",
                  "FITTING_VIEW panel=0 slot=11", "dirty=1", "discard=1", "discard=0",
                  "FITTING_VIEW panel=2", "discard=1", "PLAYER_INPUT Shot focus=SWayfinderMenu",
                  "PLAYER_INPUT Shot focus=SViewport", "LogExit: Exiting."):
        _, found, data = data.partition(token)
        if not found:
            return False
    return True


def smoke_fitting(job, key, slot, *, prior=None):
    profile = ROOT / "Tests" / ("PlayerProof-Window" + key)
    log = LOG / (key + "-Creator.log")
    if prior is None and (profile.exists() or log.exists()):
        raise SmokeFailed("Creator needs a fresh isolated profile")
    run_smoke([slot / "Windows/UnwrittenLands.exe", "-unattended", "-RenderOffscreen", "-NoSound",
         "-SaveToUserDir", f"-UserDir={profile}", "-Windowed", "-ForceRes", "-ResX=1280",
         "-ResY=720", "-Deterministic", "-fps=24", "-seconds=21", "-NoIni", "-NoScreenMessages",
         f"-abslog={log}", "-ExecCmds=CsvProfile FRAMES=470", "-csvExecCmds=" + fitting_input()],
        LOG / (key + "-CreatorProcess.log"), prior=prior)
    data = log.read_text(errors="replace")
    if (not matches_build(data, job) or not fitting_ready(data) or
            len(list((profile / "Saved/Screenshots/Windows").glob("*.png"))) != 10):
        raise SmokeFailed("Ordinary F10 creator activation or discard recovery incomplete")


def smoke(job, *, resume_return=False, resume_lantern_control=False):
    prior = job if resume_return else None
    key = f"{job['id']:03}"
    slot = SLOTS / str(job["id"])
    log = LOG / (key + "-Smoke.log")
    if resume_return and (not job.get("riverbank") or not job.get("valleys")
            or load(ACTIVE) != job or load(slot / "receipt.json") != job
            or load(LOG / (key + "-files.json")) != Retention.manifest(slot)
            or load(LATEST)["id"] >= job["id"]):
        raise RuntimeError("Unverified Riverbank stage")
    if resume_lantern_control:
        if (resume_return or not job.get("lantern_private") or load(ACTIVE)!=job
                or load(slot/"receipt.json")!=job or load(LOG/(key+"-request.json"))!=job
                or load(LOG/(key+"-files.json"))!=Retention.manifest(slot)
                or load(LATEST)["id"]>=job["id"] or (LOG/(key+"-verified.json")).exists()
                or (ROOT/"lantern-private-installed.json").exists()):
            raise RuntimeError("Exact intact private staged candidate required for control recovery")
    if job.get("lantern_private"):
        import LanternQualification
        if not LanternQualification.qualify_staged(job,sys.modules[__name__],resume_control=resume_lantern_control):
            raise SmokeFailed("Required native Lantern twin comparison failed; pointer unchanged")
    # Independent tactile-floor evidence, as with other supplementary
    # native diagnostics; required Lantern and baseline flight gates remain
    # unchanged. A failed/missing witness must be reported as unqualified.
    if job.get("lantern_private") and job.get("ground_contact_witness") is True:
        try:
            import GroundContactQualification
            ground_ok=GroundContactQualification.qualify_staged(job,sys.modules[__name__])
            print("Ground contact staged evidence:",ground_ok,flush=True)
            if job["lantern_private"].get("aspen_trial") and not ground_ok:raise SmokeFailed("Aspen staged ground contact not qualified")
        except Exception as error:
            print("Ground contact staged evidence interrupted:",str(error),flush=True)
            if job["lantern_private"].get("aspen_trial"):raise
    if job.get("lantern_test_preview") is True:
        from LauncherQualification import validate as validate_preview_launcher
        validate_preview_launcher(ROOT,Path(__file__).parent)
        # The comparison is independently proven; this is NOT a normal
        # publication, nor a waiver or success claim for any practice gate.
        # The normal latest pointer and its verified receipt remain intact.
        with lock("registry"):
            if load(ACTIVE)!=job or load(slot/"receipt.json")!=job:
                raise RuntimeError("Preview registry mismatch")
            if load(LOG/(key+"-files.json"))!=Retention.manifest(slot):
                raise RuntimeError("Preview stage changed")
            if not LanternQualification.proof_passed(job,load(LOG/(key+"-lantern-gate.json")),sys.modules[__name__]):
                raise RuntimeError("Preview environment proof invalid")
            write(LOG/(key+"-preview.json"),job)
            write(ROOT/"lantern-preview.json",job)
            os.replace(ACTIVE,LOG/(key+"-preview-published.json"))
        print("PRIVATE ENVIRONMENT PREVIEW ready; stable unchanged",key,job["sha"],flush=True)
        return
    if job.get("practice_gate"):
        import PracticeQualification
        if not PracticeQualification.qualify_staged(job,sys.modules[__name__]):
            if job.get("living_air_diagnostics") is True:
                # The failed required gate remains terminal; this is a
                # bounded, isolated supplementary evidence path, never a
                # verified receipt or a new publication route.
                try:
                    import LivingAirQualification
                    LivingAirQualification.qualify_failed_stage(job,sys.modules[__name__])
                except Exception as error:
                    print("Separate staged Living Air diagnostic interrupted:",str(error),flush=True)
            raise SmokeFailed("Required exact native practice proof failed; pointer unchanged")
    banks=job["map"].endswith("/L_Windward") and "Windward banks" in job.get("dependencies","")
    run_smoke(
        [
            slot / "Windows/UnwrittenLands.exe",
            "-unattended",
            "-NoSound",
            "-nosplash",
            "-RenderOffscreen",
            "-MeadowAudit",
            # Collect evidence only. The packaged game must enable animals itself.
            *(["-WildsAudit"] if wildlife_required(job) else []),
            "-ResX=1280",
            "-ResY=720",
            "-Windowed",
            f"-UserDir={ROOT / 'Tests' / key}",
            "-SaveToUserDir",
            f"-abslog={log}",
            "-benchmark",
            "-fps=60",
            # Cover the entire grove on foot, including cold pipeline preparation.
            *(["-seconds=16" if "Spruce" in job.get("verdant", []) else "-seconds=8",
               "-ReachAudit"] if banks else ["-seconds=4"]),
            "-LogCmds=LogCharacterMovement VeryVerbose",
            "-ExecCmds=Input.+key W",
        ],
        LOG / (key + "-process.log"), prior=prior,
    )
    data = log.read_text(errors="replace")
    locations = [
        (float(x), float(z))
        for x, z in re.findall(
            r"FindFloor: BP_ThirdPersonCharacter.*?X=([-\d.]+) Y=[-\d.]+ Z=([-\d.]+)",
            data,
        )
    ]
    if not (
        job["map"] in data
        and (not job.get("build_identity") or matches_build(data, job))
        and "LogExit: Exiting." in data
        and (not wildlife_required(job) or wildlife_visible(data))
        and (not banks or windward_banks(data))
        and (not banks or not job.get("cape_velocity") or (
            "CAPE_VELOCITY admittedAsset=1" in data and
            re.search(r"CAPE_VELOCITY id=[1-9]\d* vertices=2139 reset=[01]\b", data)
        ))
        and (not banks or "verdant" not in job or verdant_ready(data, job["verdant"]))
        and ("Discovery default" not in job.get("dependencies", "") or
             "GENESIS_DISCOVERY gaze=active field=ready" in data)
        and ("LocalOutfit bindings" not in job.get("dependencies", "") or (
            "GENESIS_OUTFIT Wren Ridge Welt" in data and "GENESIS_OUTFIT incomplete" not in data
            and "Failed to compile Material" not in data))
        and ("Wren hair" not in job.get("dependencies", "") or (
            "EMBODY_HAIR bound mesh=SM_WrenFace finish=M_ChestnutFace guides=" in data
            and "EMBODY_HAIR unavailable" not in data))
        and re.search(r"GENESIS_ISLAND digest=[0-9a-f]{8} vertices=66049 ", data)
        and (not job["map"].endswith("/L_Windward") or populated_coast(
            data, (SRC / "Content/UnwrittenLands/Environment/M_Rill.uasset").is_file()))
        and "Fatal error" not in data
        and len(locations) > 30
        and locations[-1][0] - locations[0][0] > 150
        and min(z for x, z in locations) > 0
        and not list(slot.rglob("Saved"))
        and (ROOT / "Tests" / key / "Saved").exists()
    ):
        raise SmokeFailed("Smoke inconclusive, pointer unchanged")
    if job.get("live_creator") and job.get("ridge"):
        preflight()
        smoke_fitting(job, key, slot, prior=prior)
    if job.get("cove"):
        destinations = tuple(VALLEYS) if job.get("uplands") else ("Cove", "Birch", "Bluff")
        if job.get("wildwood"):
            destinations += ("Wildwood",)
        if job.get("corrie"):
            destinations += ("Corrie",)
        if job.get("ridge"):
            destinations += ("Ridge",)
        if job.get("riverbank"):
            destinations += ("Riverbank",)
        for place in (destinations if job.get("valleys") else ("Cove",)):
            preflight()
            smoke_cove(key, slot, job.get("cove_art", ()), place, job.get("woodland_brush", False),
                       job.get("woodland_bower", False), job.get("woodland_branches", False),
                       job.get("woodland_midstory", False), job.get("woodland_prepared", False),
                       job.get("woodland_nursery", False), job.get("woodland_boughs", False),
                       job.get("woodland_brushwood", False), job.get("woodland_sunleaf", False),
                       job.get("valley_gallery", False), job.get("woodland_banks", False),
                       stag=job.get("coastal_stag", False), pine=job.get("resident_pine", False),
                       rabbit=job.get("resident_rabbit", False), prior=prior,
                       palmate=job.get("wildwood_palmate", False), highwood=job.get("highwood", False))
    with lock("registry"):
        if load(ACTIVE) != job or load(slot / "receipt.json") != job:
            raise RuntimeError("Registry mismatch")
        if load(LOG / (key + "-files.json")) != Retention.manifest(slot):
            raise RuntimeError("Stage changed during smoke")
        if job.get("practice_gate") and not PracticeQualification.proof_passed(job,load(LOG / (key + "-practice-gate.json"))):
            raise RuntimeError("Practice publication proof invalid")
        if job.get("lantern_private") and not LanternQualification.proof_passed(job,load(LOG / (key + "-lantern-gate.json")),sys.modules[__name__]):
            raise RuntimeError("Lantern publication proof invalid")
        if (job.get("lantern_private") or {}).get("aspen_trial"):
            # An actual fully smoke-tested trial is not the normal stable publication.
            write(LOG/(key+"-aspen-trial.json"),job)
            os.replace(ACTIVE,LOG/(key+"-aspen-trial-qualified.json"))
            print("PRIVATE ASPEN TRIAL qualified; default release unchanged",key,job["sha"],flush=True)
            return
        write(LOG / (key + "-verified.json"), job)
        write(LATEST, job)
        os.replace(ACTIVE, LOG / (key + "-published.json"))
    print("Published", key, job["sha"])


if __name__ == "__main__":
    if len(sys.argv) == 4:
        print("Durable request", enqueue(*sys.argv[1:]), flush=True)
    worker()
