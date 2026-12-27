"""Read-only Foundry view model and allowlisted operator requests. No GUI/native imports."""
from dataclasses import dataclass
from pathlib import Path
from collections import Counter
import json
import re
import shutil
import time
import uuid
import FoundryOperator as Operator

MAX_PENDING = 4096
DETAIL_LIMIT = 128
DETAIL_BYTES = 2 * 1024 * 1024

@dataclass
class Snapshot:
    raw: dict
    gaming: dict
    pending: dict
    pending_complete: bool
    machine: dict
    observed_at: float
    warnings: tuple

@dataclass(frozen=True)
class Row:
    key: tuple
    project: str
    state: str
    priority: str
    age: str
    reason: str

@dataclass(frozen=True)
class Action:
    enabled: bool
    reason: str
    argv: tuple = ()
    confirm: str = ""

def pending_metadata(root, state):
    """Use the existing exact Pending reader, bounded for a quiet periodic poll."""
    folder = Path(root) / "Pending"
    if not folder.exists():
        return {}, True, ()
    if not folder.is_dir() or folder.resolve() != folder.absolute() or folder.is_symlink():
        return {}, False, ("Pending inventory is redirected or unavailable",)
    paths = list(folder.glob("*.json"))
    if len(paths) > MAX_PENDING:
        return {}, False, ("Pending record limit exceeded; use Core inspection",)
    pending = {}
    warnings = []
    budget = DETAIL_BYTES
    details = len(paths) <= DETAIL_LIMIT
    if not details:
        warnings.append("Pending detail budget exceeded; IDs shown, cancellation unavailable")
    for path in sorted(paths):
        key = path.stem
        if not state.ID.fullmatch(key):
            warnings.append("Invalid pending record name; details incomplete")
            details = False
            continue
        pending[key] = {"record": {}, "digest": None}
        # Do not read unbounded per-record contents or follow redirected metadata.
        if not details:
            continue
        try:
            size = path.stat().st_size
            if size > budget:
                details = False
                warnings.append("Pending detail byte budget reached; cancellation unavailable")
                continue
            record, digest = state.pending(root, key)
            pending[key] = {"record": record, "digest": digest}
            budget -= size
        except (ValueError, OSError, KeyError, TypeError) as exc:
            warnings.append(f"Pending {key}: {exc}")
    complete = details and all(x["digest"] for x in pending.values()) and not warnings
    return pending, bool(complete), tuple(warnings)

def observe_machine(host_root, queue_root, worker, at):
    """Observations only: never call admission, acquire a lease or start a process."""
    result = {"player": None, "busy": None, "worker": "unverified",
              "gpu": "unavailable: no reviewed GPU/VRAM readback",
              "reservation": "not exposed by current status API"}
    try:
        import psutil
        # Only names and the exact scheduler identity; do not inspect command lines.
        names = {(p.info["name"] or "").lower() for p in psutil.process_iter(["name"])}
        known_player = set()
        path = Path(queue_root) / "PlayerProcesses.txt"
        if path.exists():
            if path.is_symlink() or path.resolve() != path.absolute() or path.stat().st_size > 4096:
                raise ValueError("External player inventory cannot be verified")
            known_player = {x.strip().lower() for x in path.read_text(encoding="utf-8-sig").splitlines() if x.strip()}
        host = Path(host_root)
        player_lease = any(host.glob("lease-*"))
        grace = 0.0
        try:
            age = at - (host / "last-player-exit").stat().st_mtime
            grace = 30.0 - age if -1 <= age < 30 else 0.0
        except FileNotFoundError:
            pass
        player = bool(player_lease or grace > 0 or
                      any(re.fullmatch(r"(unwrittenlands|unrealgame)(-win64-\w+)?\.exe", n) for n in names)
                      or names & known_player)
        native_names = {"unrealeditor.exe", "unrealeditor-cmd.exe", "shadercompileworker.exe",
                        "unrealbuildtool.exe", "automationtool.exe", "cl.exe", "link.exe",
                        "clang-cl.exe", "msbuild.exe"}
        active = (host / "active.json").exists()
        pending = (host / "pending.json").exists()
        result.update(player=player, player_lease=player_lease, player_grace_seconds=max(0, grace),
                      native_processes=sorted(names & native_names), package_active=active,
                      package_pending=pending, busy=bool(player or names & native_names or active or pending),
                      reason="Observed process names, lease markers and package state; worker rechecks actual admission")
        # A dotnet-hosted UBT may be invisible to name-only sampling; remain
        # explicitly observation-only. First CPU reading may be a warmup.
        cpu = psutil.cpu_percent(interval=None)
        result["cpu_percent_sample"] = cpu
        result["ram_available_bytes"] = psutil.virtual_memory().available
        if not worker:
            result["worker"] = "no worker heartbeat recorded"
        else:
            try:
                proc = psutil.Process(worker["pid"])
                exact = proc.create_time() == worker["started"] and proc.is_running()
                result["worker"] = "recorded worker identity live" if exact else "recorded worker identity no longer live"
                result["worker_heartbeat_seconds"] = max(0, at - worker["heartbeat"])
            except psutil.NoSuchProcess:
                result["worker"] = "recorded worker exited"
            except (psutil.AccessDenied, ValueError, KeyError, TypeError):
                result["worker"] = "worker identity unavailable; do not infer idle"
    except (ImportError, OSError, ValueError, KeyError, TypeError) as exc:
        result.update(player=None, busy=None, reason=f"Machine observation unavailable: {exc}")
    except Exception as exc:  # psutil races/permissions are observations, not admission.
        result.update(player=None, busy=None, reason=f"Machine observation uncertain: {type(exc).__name__}")
    for drive in dict.fromkeys((Path.home().anchor, Operator.ROOT.anchor)):
        if not drive:
            continue
        drive = Path(drive).as_posix()
        try:
            result[drive + "free_bytes"] = shutil.disk_usage(drive).free
        except OSError:
            result[drive + "free_bytes"] = None
    return result

def read_snapshot(root, state, host_root=Operator.HOST_ROOT, clock=time.time, observer=observe_machine):
    args = Operator.build_parser().parse_args(["--root", str(root), "status"])
    actual = Operator.dispatch(args, state, host_root)
    if actual.get("status") != "READ_ONLY":
        raise ValueError("Actual read-only scheduler status unavailable")
    raw = actual["scheduler"]
    pending, complete, warnings = pending_metadata(root, state)
    at = clock()
    return Snapshot(raw, actual["gaming"], pending, complete, observer(host_root, root, raw.get("worker"), at), at, warnings)

def _section(s, kind):
    raw = s.raw
    if kind == "grant":
        return raw.get("grants", {})
    if kind == "claim":
        return raw.get("claims", {})
    if kind == "pending":
        return s.pending
    if kind == "routine":
        return raw.get("routines", {}).get("routines", {})
    if kind == "standing-review":
        return raw.get("auto_reviews", {})
    if kind == "standing-policy":
        return raw.get("auto_policies", {}).get("policies", {})
    return {}

def _state(row):
    return str(row.get("status", row.get("state", "unclassified")))

def _age(s, row):
    at = row.get("queued_at", row.get("at", row.get("created_at")))
    if not isinstance(at, (int, float)):
        return "unknown"
    return f"{max(0, int(s.observed_at-at))} s"

def rows(s):
    items = []
    evaluation = s.raw.get("evaluation") or {}
    reasons = evaluation.get("reasons", {})
    for kind in ("grant", "pending", "claim", "routine", "standing-policy", "standing-review"):
        for key, r in _section(s, kind).items():
            if not isinstance(r, dict):
                continue
            if kind == "pending" and key in _section(s, "grant"):
                continue
            p = s.pending.get(key, {}).get("record", {})
            project = str(p.get("project", r.get("project", r.get("routine", ""))))
            if kind == "claim":
                routine = r.get("routine")
                project = routine.get("id", "") if isinstance(routine, dict) else str(routine or "")
            status = "pending / not admitted" if kind == "pending" else ("enabled" if r.get("enabled") else "disabled") if kind in ("routine", "standing-policy") else _state(r)
            reason = str(reasons.get(key, r.get("reason", "")))
            if kind == "claim" and isinstance(r.get("result"), dict):
                reason += " | actual result recorded"
            items.append(Row((kind, key), project, status, str(r.get("priority", "")), _age(s, r), reason))
    # Visual sorting is not scheduling. The backend's evaluation is the only actual next-group hint.
    return sorted(items, key=lambda a: (a.key[0], a.project.casefold(), a.key[1]))

def detail(s, key):
    if not key:
        return "Select a record to inspect its exact inputs, state, reason and retained evidence."
    kind, ident = key
    r = _section(s, kind).get(ident)
    if r is None:
        return "Record no longer appears in the current snapshot."
    view = {"kind":kind, "id":ident, "record":r}
    if ident in s.pending:
        view["exact_pending"] = s.pending[ident]
    evaluation = s.raw.get("evaluation") or {}
    if ident in evaluation.get("reasons", {}):
        view["latest_scheduler_reason"] = evaluation["reasons"][ident]
    if evaluation.get("selected"):
        view["latest_selected_group"] = evaluation["selected"]
    if kind == "grant":
        view["known_dependents"] = sorted(k for k,v in s.pending.items() if ident in v.get("record", {}).get("depends", []))
        view["dependent_inventory_complete"] = s.pending_complete
        routine = r.get("routine")
        view["routine"] = _section(s, "routine").get(routine)
    # No opening arbitrary file paths or running text from the record.
    return json.dumps(view, indent=2, ensure_ascii=False)

def lifecycle_summary(s):
    life = s.raw.get("lifecycle")
    if not isinstance(life,dict):
        return "Worker lifecycle unsupported by this status API"
    effective=life.get("effective","unknown")
    generation=life.get("generation","?")
    message=f"Worker lifecycle: {effective} | generation {generation} | {life.get('reason','No reason recorded')}"
    if life.get("restart_requires_explicit_start") is True:
        message += " | Restart pending: wait for observed stopped, then explicit Start"
    if effective=="stopped":
        message += " | Backend still checks daemon lock and owned child"
    elif effective=="starting":
        message += " | Await actual worker identity acknowledgement"
    elif effective in ("stale","unknown","stopping"):
        message += " | No running or stopped success inferred"
    return message

def response_message(result):
    req=result.get("request",{})
    actual=result.get("actual",result.get("gaming",{}))
    if result.get("status")=="DURABLE_WORKER_LIFECYCLE_RESULT":
        observed=actual.get("effective","unknown") if isinstance(actual,dict) else "unknown"
        return (f"Worker lifecycle response: {req} | observed {observed} | "
                f"{actual.get('reason','') if isinstance(actual,dict) else ''}. "
                "Request recorded; not a native launch or proof of a future worker state. Refresh confirms actual identity and safe exit.")
    return f"Backend response: {result.get('status')} | {req} | {actual}. Saved request/state only; no native launch."

def dispatch_notes(raw, gaming, machine):
    """Observations for both status surfaces. Only the worker can admit work."""
    notes = []
    claims = raw.get("claims", {})
    for key, claim in claims.items():
        if claim.get("state") == "recovery_hold" and claim.get("uncertain"):
            notes.append(f"Recovery hold {key} ({claim.get('stage')}): Core must verify exit and reconcile")
    if machine.get("player") is True:
        notes.append("Player or grace: wait for exit and grace, then recheck")
    elif machine.get("player") is None:
        notes.append("Player state unknown: verify before admission")
    if machine.get("native_processes") or machine.get("package_active") or machine.get("package_pending"):
        notes.append("Native or package activity: recheck resources and lease")
    if gaming.get("requested"):
        notes.append(f"Gaming Mode: {gaming.get('reason', 'active')} (owner release required)")
    control = raw.get("control", {})
    mode = control.get("mode")
    if mode == "paused":
        notes.append("Paused: explicit resume required")
    elif mode == "draining":
        notes.append("Draining: current cohort only, then manual")
    elif mode == "manual" and not control.get("request"):
        notes.append("Manual: new claim requires a run request")
    life = (raw.get("lifecycle") or {}).get("effective", "unknown")
    if life != "running":
        wake = {"stopped": "explicit Core start required", "starting": "await identity acknowledgement",
                "stop_requested": "await safe stop and exit", "stopping": "await actual exit"}
        notes.append(f"Worker {life}: {wake.get(life, 'verify identity and reconcile')}")
    if not any(r.get("enabled") is True for r in raw.get("routines", {}).get("routines", {}).values()):
        notes.append("No enabled routine: Core review required")
    return notes


def summary(s):
    c = s.raw.get("control", {})
    claims = _section(s, "claim")
    gc = Counter(_state(r) for r in _section(s, "grant").values())
    active = [f"{k[:12]} | {r.get('stage','?')} | {_state(r)} | {r.get('reason','')}" for k,r in claims.items() if _state(r) in ("ready","running","deferred")]
    evaluation = s.raw.get("evaluation") or {}
    notes = dispatch_notes(s.raw, s.gaming, s.machine)
    restriction = " | ".join(notes) or "Worker must still validate every native admission"
    inactive = "No running stage recorded" if notes else "No active claim in the recorded snapshot"
    return (f"Mode: {c.get('mode','unknown').upper()} | generation {c.get('generation','?')} | {restriction}\n"
            f"Worker: {s.machine.get('worker','unknown')} | request: {c.get('request')}\n"
            f"{lifecycle_summary(s)}\n"
            f"Grants: {dict(gc)} | registry generation: {s.raw.get('routines',{}).get('generation','?')} | "
            f"Last evaluated group: {evaluation.get('selected',[])}\n"
            + ("Running/retained: " + "; ".join(active) if active else inactive))

def _no(reason):
    return Action(False, reason)
def _yes(*args, confirm=""):
    return Action(True, "Available; backend validates exact current state", tuple(map(str,args)),confirm)

def action(s, name, key=None, *, level=None, resume=None):
    """Only explicit typed operator actions; no arbitrary command or backend method."""
    c = s.raw.get("control", {})
    generation = c.get("generation")
    mode = c.get("mode")
    if name in {"start","stop","restart"}:
        life=s.raw.get("lifecycle")
        if not isinstance(life,dict) or type(life.get("generation")) is not int or life["generation"]<0:
            return _no("Exact lifecycle status unsupported or unavailable")
        effective=life.get("effective")
        if name=="start" and effective=="stopped" and life.get("can_start") is True:
            return _yes("start-worker","--generation",life["generation"],"--apply",
                        confirm="Request actual local managed worker start? Backend must verify trusted installation, daemon lock and no owned child. Native admission still applies; running requires actual worker acknowledgement.")
        if name=="stop" and effective in ("running","starting","stale") and life.get("can_stop") is True:
            return _yes("stop-worker","--generation",life["generation"],"--apply",
                        confirm="Request safe stop/reconcile? No process is killed. Any current native stage finishes at a safe boundary; wait for observed stopped.")
        if name=="restart" and effective=="running" and life.get("can_stop") is True and life.get("restart_requires_explicit_start") is not True:
            return _yes("restart-worker","--generation",life["generation"],"--apply",
                        confirm="Request safe stop for restart? This does not start a replacement. After verified exit, explicitly choose Start worker. Current native stage is not killed.")
        return _no(f"Lifecycle {effective or 'unknown'}: {life.get('reason','not eligible')}; refresh for actual state")
    if name in {"skip","settings"}:
        why = "Not exposed by reviewed operator API" if name != "skip" else "Per-check optional Skip is not implemented; whole-grant skip is not safe here"
        return _no(why)
    if name in ("gaming-on","gaming-off"):
        if not s.gaming.get("readable"):
            return _no("Gaming gate ownership unavailable")
        if name=="gaming-on" and s.gaming.get("requested"):
            return _no("Existing gate already active; not overwritten")
        if name=="gaming-off" and (not s.gaming.get("requested") or not s.gaming.get("foundry_owned")):
            return _no("Only exact Foundry-owned marker can be released")
        return _yes("gaming","on" if name=="gaming-on" else "off","--apply")
    if type(generation) is not int or generation < 0 or mode not in ("manual","auto","paused","draining"):
        return _no("Exact scheduler control unavailable")
    if name in ("auto","manual","pause","drain"):
        target={"auto":"auto","manual":"manual","pause":"paused","drain":"draining"}[name]
        if mode == target:
            return _no("Already in requested mode")
        return _yes(name,"--generation",generation,"--apply")
    if name=="resume":
        if mode not in ("paused","draining") or resume not in ("auto","manual"):
            return _no("Choose explicit Auto or Manual for resume")
        return _yes(name,"--generation",generation,"--mode",resume,"--apply")
    if name in ("run-next","run-now"):
        if mode not in ("auto","manual") or c.get("request") is not None:
            return _no("Current pause/drain or existing durable request prevents dispatch")
        if s.gaming.get("requested") or s.machine.get("player") is not False:
            return _no("Gaming/player restriction or uncertain player state")
        if name=="run-next":
            return _yes(name,"--generation",generation,"--apply")
    if not key or len(key)!=2:
        return _no("Select an exact grant or claim")
    kind,ident=key
    r=_section(s,kind).get(ident)
    if not isinstance(r,dict) or not re.fullmatch("[a-f0-9]{32}",ident):
        return _no("Exact selected record unavailable")
    claims=_section(s,"claim")
    if name=="retry":
        if kind!="claim" or r.get("state") not in ("failed","held","recovery_hold") or r.get("child") is not None or r.get("uncertain") or type(r.get("attempt")) is not int:
            return _no("Only exact safe held claim; uncertain recovery requires Core reconciliation")
        if any(k!=ident and v.get("state") in ("ready","running","deferred") for k,v in claims.items()):
            return _no("Another active claim owns scheduler slot")
        if r.get("stage")=="freeze":
            if r.get("batch") or not all(s.pending.get(k,{}).get("digest")==r.get("record_sha256",{}).get(k) and s.pending.get(k,{}).get("digest") for k in r.get("ids",[])):
                return _no("Exact original pending cohort not available")
        elif not r.get("batch") or r.get("stage") not in ("prepare","build","test"):
            return _no("No exact frozen batch/stage")
        return _yes(name,ident,"--attempt",r["attempt"],"--apply")
    if kind!="grant" or r.get("status") not in ("ready","held") or r.get("claim") is not None or any(ident in x.get("ids",[]) for x in claims.values()) or type(r.get("revision")) is not int:
        return _no("Only unused ready/held grant; no active or frozen cancellation")
    if name=="run-now":
        if r.get("status")!="ready":
            return _no("Selected grant is not ready")
        if r.get("admitted_by")=="standing_policy":
            p=_section(s,"standing-policy").get(r.get("policy_id"))
            if not p or not p.get("enabled") or p.get("routine")!=r.get("routine"):
                return _no("Standing policy no longer eligible")
        return _yes(name,ident,"--generation",generation,"--apply")
    if name in ("hold","release"):
        if r.get("status") == ("held" if name=="hold" else "ready"):
            return _no("Grant already in requested state")
        return _yes(name,ident,"--revision",r["revision"],"--apply")
    if name in ("prioritize","deprioritize"):
        if level not in ((1,2) if name=="prioritize" else (-1,-2)) or r.get("priority")==level:
            return _no("Choose a different supported priority level")
        return _yes(name,ident,"--level",level,"--revision",r["revision"],"--apply")
    if name=="cancel":
        if not s.pending_complete or not s.pending.get(ident,{}).get("digest"):
            return _no("Dependents/selected pending metadata not fully verified; use Hold or Core review")
        dependents=sorted(k for k,v in s.pending.items() if ident in v.get("record",{}).get("depends",[]))
        text=("Cancel unused grant "+ident+"? This records terminal NOT RUN, keeps source/receipts, and never stops an active process. "
              +"Known pending dependents: "+(", ".join(dependents) if dependents else "none")+"; new submissions may arrive. Hold is reversible.")
        return _yes(name,ident,"--revision",r["revision"],"--apply",confirm=text)
    return _no("Unsupported operator action")

def execute(action_value, state, *, root=Operator.ROOT, host_root=Operator.HOST_ROOT):
    if not action_value.enabled or not action_value.argv:
        raise ValueError(action_value.reason)
    # Typed parser and existing operator dispatch are the sole writer.
    # UI command ID is local observation only; backend CAS is authoritative.
    request_id=uuid.uuid4().hex
    a=Operator.build_parser().parse_args(["--root",str(root),*action_value.argv])
    allowed={"auto","manual","pause","drain","resume","run-next","run-now","hold","release","cancel","prioritize","deprioritize","retry","gaming","start-worker","stop-worker","restart-worker"}
    if a.command not in allowed or not a.apply:
        raise ValueError("Unsupported or non-explicit panel command")
    out=Operator.dispatch(a,state,host_root)
    return {**out,"panel_request_id":request_id,"panel_id_durable":False}
