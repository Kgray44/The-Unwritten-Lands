"""Operator-only Foundry controls and read-only local status.

This CLI requests durable actions; explicitly starting the fixed local scheduler
does not itself invoke native operations. It never builds, publishes, preempts
a claim, or executes arbitrary submission commands.
"""
import argparse
from collections import Counter
import html
import importlib
import json
from pathlib import Path
import sys
from Foundry import ROOT
import FoundryGaming as Gaming

HOST_ROOT = ROOT.parent.parent
MODES = {"auto": "auto", "manual": "manual", "pause": "paused",
         "drain": "draining"}
GRANTS = {"hold": "held", "release": "ready", "cancel": "cancelled",
          "skip": "skipped"}
MUTATIONS = {*MODES, *GRANTS, "resume", "run-next", "run-now",
             "prioritize", "deprioritize", "retry", "reconcile", "admit", "register", "start-worker", "stop-worker", "restart-worker"}


def gaming_status(host_root=HOST_ROOT):
    return Gaming.read_status(host_root)

def integer(value):
    try:
        n = int(value)
    except ValueError as exc:
        raise argparse.ArgumentTypeError("integer required") from exc
    if n < 0:
        raise argparse.ArgumentTypeError("nonnegative generation/revision required")
    return n


def build_parser():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--root", type=Path, default=ROOT,
                     help="local queue root; default is the actual Foundry queue")
    cli.add_argument("--format", choices=("text", "json", "html"), default="text",
                     help="html is a static read-only status report on stdout")
    sub = cli.add_subparsers(dest="command", required=True)
    sub.add_parser("status", help="actual control, queue, claims and worker")
    inspect = sub.add_parser("inspect", help="exact routine, grant, or claim ID")
    inspect.add_argument("id")
    sub.add_parser("history", help="retained claims and observations, including active")
    explain = sub.add_parser("explain", help="actual records and control semantics")
    explain.add_argument("id", nargs="?")
    gaming=sub.add_parser("gaming", help="explicit owner gate; default read only")
    gaming.add_argument("mode",nargs="?",choices=("status","on","off"),default="status")
    gaming.add_argument("--apply",action="store_true",help="explicit Foundry-owned marker action")

    def mutation(name, help_text, cas=None):
        p = sub.add_parser(name, help=help_text)
        p.add_argument("--apply", action="store_true",
                       help="explicitly commit; omitted means read-only dry-run")
        if cas:
            p.add_argument("--"+cas, required=True, type=integer,
                           help="expected exact current "+cas)
        return p

    for name in ("start-worker","stop-worker","restart-worker"):
        mutation(name,"Exact local managed worker lifecycle; restart requests safe stop, then explicit start","generation")
    for name, target in MODES.items():
        mutation(name, "set durable "+target+" mode", "generation")
    resume = mutation("resume", "resume to an explicit auto or manual mode", "generation")
    resume.add_argument("--mode", required=True, choices=("auto","manual"))
    mutation("run-next", "request one next safe compatible batch", "generation")
    now = mutation("run-now", "request next safe batch containing exact ready ID", "generation")
    now.add_argument("id")
    for name, target in GRANTS.items():
        p = mutation(name, "set pending grant "+target+"; never interrupt a claim", "revision")
        p.add_argument("id")
    for name, levels in (("prioritize",(1,2)),("deprioritize",(-1,-2))):
        p = mutation(name, "set exact pending priority level", "revision")
        p.add_argument("id");p.add_argument("--level",type=int,required=True,choices=levels)
    retry = mutation("retry", "explicitly retry exact safely held claim", "attempt")
    retry.add_argument("id")
    reconcile=mutation("reconcile","explicitly reconcile an uncertain crashed claim before retry","attempt")
    reconcile.add_argument("id")
    reconcile.add_argument("--reviewed-no-owned-process",action="store_true",
                           help="operator independently verified no matching owned process remains")
    grant = mutation("admit", "admit exact pending commit to a trusted routine")
    grant.add_argument("id");grant.add_argument("commit");grant.add_argument("routine")
    grant.add_argument("--priority",type=int,choices=(-2,-1,0,1,2),default=0)
    routine = mutation("register", "register exact typed routine JSON", "generation")
    routine.add_argument("file",type=Path)
    return cli


def sections(status):
    registry=status.get("routines",{})
    return {"routines":registry.get("routines",{}),"grants":status.get("grants",{}),
            "claims":status.get("claims",{}),"standing_policies":status.get("auto_policies",{}).get("policies",{}),"standing_reviews":status.get("auto_reviews",{})}


def inspect_records(status, key):
    matches={name:rows[key] for name,rows in sections(status).items()
             if isinstance(rows,dict) and key in rows}
    if not matches:
        raise ValueError("No exact routine/grant/claim/standing-policy ID: "+key)
    return {"id":key,"records":matches}


def command_plan(a):
    c=a.command
    if c in ("start-worker","stop-worker","restart-worker"):
        return {"operation":c.replace("-","_"),"expected_generation":a.generation}
    if c in MODES or c=="resume":
        return {"operation":"set_control","mode":MODES[c] if c in MODES else a.mode,
                "expected_generation":a.generation}
    if c in ("run-next","run-now"):
        return {"operation":"request_run","expected_generation":a.generation,
                "target":a.id if c=="run-now" else None}
    if c in GRANTS:
        return {"operation":"set_grant","submission_id":a.id,
                "expected_revision":a.revision,"status":GRANTS[c]}
    if c in ("prioritize","deprioritize"):
        return {"operation":"set_grant","submission_id":a.id,
                "expected_revision":a.revision,"priority":a.level}
    if c=="retry":
        return {"operation":"retry","claim_id":a.id,"expected_attempt":a.attempt}
    if c=="reconcile":
        if not a.reviewed_no_owned_process:
            raise ValueError("Reconciliation requires independent operator process review")
        return {"operation":"reconcile","claim_id":a.id,"expected_attempt":a.attempt,
                "reviewed_no_owned_process":True}
    if c=="admit":
        return {"operation":"admit","submission_id":a.id,"commit":a.commit,
                "routine_id":a.routine,"priority":a.priority}
    if c=="register":
        if not a.file.is_file() or a.file.stat().st_size>65536:
            raise ValueError("Supply a local routine JSON under 64 KiB")
        routine=json.loads(a.file.read_bytes())
        if not isinstance(routine,dict):
            raise ValueError("Routine must be a JSON object")
        return {"operation":"register_routine","routine":routine,
                "expected_generation":a.generation}
    raise ValueError("Unsupported operation")


def dispatch(a,state,host_root=HOST_ROOT):
    if a.command=="gaming":
        if a.mode=="status":
            if a.apply:raise ValueError("Gaming status is read-only; omit --apply")
            return {"gaming":gaming_status(host_root),"read_only":True,
                    "automatic_player_detection_independent":True}
        if not a.apply:
            return {"status":"DRY_RUN_NO_MUTATION","gaming":gaming_status(host_root),
                    "requested_mode":a.mode,"native_launched":False}
        if host_root==HOST_ROOT and a.root!=ROOT:
            raise ValueError("An alternate queue root cannot mutate the global gaming gate; use the default explicit operator command")
        return {"status":"ACTUAL_GATE_RESULT","gaming":Gaming.set_gaming(host_root,a.mode=="on"),
                "automatic_player_detection_independent":True,"native_launched":False}
    if a.command in MUTATIONS:
        plan=command_plan(a)
        if not a.apply:
            return {"status":"DRY_RUN_NO_MUTATION","request":plan,
                    "native_launched":False,"publication_authority":False}
        args={k:v for k,v in plan.items()if k!="operation"}
        # Typed operator actions only, never an arbitrary function/argv
        # taken from a routine or contribution.
        if a.command in ("start-worker","stop-worker","restart-worker"):
            lifecycle_ops={"start-worker":state.start_worker,"stop-worker":state.stop_worker,"restart-worker":state.restart_worker}
            result=lifecycle_ops[a.command](a.root,**args)
            return {"status":"DURABLE_WORKER_LIFECYCLE_RESULT","request":plan,"actual":result,"native_launched":False,"publication_authority":False}
        ops={"set_control":state.set_control,"request_run":state.request_run,
             "set_grant":state.set_grant,"retry":state.retry,"reconcile":state.reconcile,"admit":state.admit,
             "register_routine":state.register_routine}
        result=ops[plan["operation"]](a.root,**args)
        return {"status":"DURABLE_CONTROL_RESULT","request":plan,"actual":result,
                "native_launched":False,"publication_authority":False}
    raw=state.read_status(a.root)
    if a.command=="status":
        return {"status":"READ_ONLY","scheduler":raw,"gaming":gaming_status(host_root),
                "native_launched":False,"publication_authority":False}
    if a.command=="inspect":
        return inspect_records(raw,a.id)
    if a.command=="history":
        return {"claims":raw.get("claims",{}),"evaluation":raw.get("evaluation"),
                "active_claims_included":True,"read_only":True}
    if a.command=="explain":
        result={"control":raw.get("control"),"worker":raw.get("worker"),
                "gaming":gaming_status(host_root),"evaluation":raw.get("evaluation"),
                "registry_generation":raw.get("routines",{}).get("generation"),
                "rules":{"manual":"No automatic new claim; explicit durable request only",
                         "auto":"May grant standing-scope exact submissions and claim admitted compatible work after native admission",
                         "paused":"No new claim or stage; existing safe phase is retained",
                         "draining":"Finish current claimed cohort; no new claim",
                         "run-now":"Next safe compatible batch containing target; no preemption",
                         "held":"Pending grant not eligible until explicit release",
                         "cancelled/skipped":"Terminal NOT RUN; never auto-revived",
                         "retry":"Exact safe held claim/attempt, no active process",
                         "reconcile":"Independent process review plus exact retained stage; held only, not replay"},
                "read_only":True}
        if a.id:
            result.update(inspect_records(raw,a.id))
        return result
    raise ValueError("Unsupported operator command")


def blocked_records(root, state):
    """Match bounded Blocked pairs. Legacy freeze notes have no revision pin."""
    folder = root / "Blocked"
    if not folder.exists():
        return {}
    if not folder.is_dir() or folder.resolve() != folder.absolute() or folder.is_symlink():
        raise ValueError("Blocked inventory unavailable")
    ids = set()
    for path in folder.glob("*.json"):
        key = path.name.removesuffix(".json").removesuffix(".reason")
        if not state.ID.fullmatch(key) or len(ids) >= 128 and key not in ids:
            raise ValueError("Invalid or excessive Blocked inventory")
        ids.add(key)
    rows = {}
    for key in sorted(ids):
        item = state.load(folder / (key + ".json"))
        note = state.load(folder / (key + ".reason.json"))
        if (not isinstance(item, dict) or item.get("id") != key or
                item.get("repository") != "Kgray44/The-Unwritten-Lands" or
                not isinstance(item.get("commit"), str) or not state.SHA.fullmatch(item["commit"])):
            raise ValueError("Invalid blocked submission " + key)
        row = {"revision": item["commit"], "reason": "Reason missing or mismatched; Core review required"}
        if (isinstance(note, dict) and note.get("id") == key and note.get("status") == "blocked"
                and isinstance(note.get("reason"), str) and note["reason"]):
            if note.get("revision") == item["commit"]:
                row["reason"] = note["reason"]
                row["next"] = note.get("nextAction", "Core review required")
            elif "revision" not in note:
                row["reason"] = "Unpinned legacy reason: " + note["reason"]
        rows[key] = row
    return rows


def status_text(value):
    if value.get("status")!="READ_ONLY":
        return json.dumps(value,indent=2,ensure_ascii=False)
    state=value["scheduler"];control=state.get("control",{});worker=state.get("worker")
    rows=sections(state);grants=rows["grants"];claims=rows["claims"];routines=rows["routines"]
    counts=lambda d:dict(Counter(str(v.get("status",v.get("state","unclassified"))) for v in d.values() if isinstance(v,dict)))
    lines=["FOUNDRY â€” read only",
           f"Mode: {control.get('mode','unknown')}  Generation: {control.get('generation','unknown')}",
           f"Gaming gate: {'ACTIVE / DEFER' if value['gaming']['requested'] else 'not requested'}",
           "Dispatch observations: "+(" | ".join(value.get("dispatch_notes", [])) or "Worker must still validate every native admission"),
           f"Trusted routines: {len(routines)}  Registry generation: {state.get('routines',{}).get('generation','unknown')}",
           f"Standing policies: {len(rows['standing_policies'])}  Policy generation: {state.get('auto_policies',{}).get('generation','unknown')}",
           "Standing reviews: "+json.dumps(counts(rows["standing_reviews"])),
           "Durable run request: "+json.dumps(control.get("request")),
           "Grants: "+json.dumps(counts(grants)),
           "Claims: "+json.dumps(counts(claims)),
           "Worker lifecycle: "+json.dumps(state.get("lifecycle"),ensure_ascii=False),
           "Worker heartbeat (historical observation): "+(json.dumps(worker,ensure_ascii=False)if worker else "none reported"),
           "Latest evaluation: "+json.dumps(state.get("evaluation"),ensure_ascii=False),
           "No worker has been launched by this command."]
    if "blocked_error" in value:
        lines.append("Blocked inventory unavailable: "+value["blocked_error"])
    elif "blocked" in value:
        lines.append(f"Blocked submissions: {len(value['blocked'])}")
        for key,row in value["blocked"].items():
            lines.append(f"  {key}  {row['revision']}  {row['reason']}  {row.get('next','')}")
    for heading,rows in (("Pending/admitted grants",grants),("Claims",claims),("Standing reviews",rows["standing_reviews"])):
        lines.append(heading+":")
        for key,v in sorted(rows.items()):
            if isinstance(v,dict):lines.append(f"  {key}  {v.get('status',v.get('state',v.get('stage','unclassified')))}  priority={v.get('priority','â€”')}")
    return "\n".join(lines)


def status_html(value):
    # Read-only static report, no scripts/external resources/buttons or
    # embedded raw HTML from untrusted routine/submission content.
    escaped=html.escape(status_text(value))
    details=html.escape(json.dumps(value,indent=2,ensure_ascii=False))
    return """<!doctype html><html lang="en"><meta charset="utf-8"><title>Foundry read-only snapshot</title>
<style>body{font:16px system-ui;background:#141b21;color:#f0eee6;max-width:1100px;margin:2em auto;padding:1em}pre{white-space:pre-wrap;overflow-wrap:anywhere;background:#222e37;padding:1em;border-radius:.5em}h1{color:#e2c18d}small{color:#a4b4c0}</style>
<h1>Foundry â€” local status snapshot</h1><small>Static read-only output, not a live dashboard or launch authority.</small><pre>"""+escaped+"</pre><details><summary>Exact underlying local status</summary><pre>"+details+"</pre></details></html>"


def main(argv=None,state=None,host_root=HOST_ROOT,stream=None):
    args=build_parser().parse_args(argv)
    out=stream if stream is not None else sys.stdout
    if args.format=="html" and args.command!="status":
        print("HTML is available only for read-only status",file=out)
        return 2
    try:
        if state is None and args.command!="gaming" and not(args.command in MUTATIONS and not args.apply):
            state=importlib.import_module("FoundrySchedulerState")
        value=dispatch(args,state,host_root)
        if args.command=="status":
            # Reuse the headless panel observer. It takes no locks and never runs admission.
            import FoundryPanelModel as model
            import time
            try:
                value["blocked"]=blocked_records(args.root,state)
            except (ValueError, OSError) as exc:
                value["blocked_error"]=str(exc)
            raw=value["scheduler"]
            value["machine"]=model.observe_machine(host_root,args.root,raw.get("worker"),time.time())
            value["dispatch_notes"]=model.dispatch_notes(raw,value["gaming"],value["machine"])
        if args.format=="json":text=json.dumps(value,indent=2,ensure_ascii=False)
        elif args.format=="html":text=status_html(value)
        else:text=status_text(value)
        print(text,file=out)
        return 0
    except (ValueError,OSError,KeyError,ModuleNotFoundError)as exc:
        print(json.dumps({"status":"REFUSED","reason":str(exc),"native_launched":False},ensure_ascii=False),file=out)
        return 2


if __name__=="__main__":
    raise SystemExit(main())
