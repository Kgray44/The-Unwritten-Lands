"""Explicit owner-selected D-focused package profile. Default queue is unchanged."""
from pathlib import Path
import os
import json
import re
import hashlib
import shutil
import subprocess as sp

GIB=1<<30
FLOOR=30*GIB
# Redirected bulk project, cache and temp outputs are on D:. Reserve a
# conservative additional 16 GiB for unavoidable installed-tool/OS writes
# on C: and monitor the actual debit before continuing heavy work.
C_ESTIMATE=16*GIB
D_ESTIMATE=120*GIB
# Named disposable operations, not caller-provided byte estimates. Actual
# cached retries have retained their ordinary build trees; even an earlier
# cold private editor cache was about 2.73 GB. A 32 GiB cached compile
# reservation covers substantial unexpected cache/PCH growth. The 131-image
# grouped game produced ~24 MB raw log plus screenshots; 16 GiB permits
# unexpectedly large local shader/cache writes. Portable source exports and
# compiler products are small; reserve a separate 4 GiB, never a package.
PACKAGE="package"
STUDIO_CACHED_COMPILE="studio_cached_compile"
STUDIO_RENDER="studio_render"
STUDIO_PORTABLE="studio_portable"
STUDIO_AUTHOR_GRAPH="studio_author_graph"
STUDIO_OWNER05_CLONE="studio_owner05_clone"
STUDIO_OWNER05_COMPILE="studio_owner05_cold_compile"
STUDIO_OWNER05_ORDINARY="studio_owner05_ordinary_render"
STUDIO_OWNER05_PLAY="studio_owner05_attended_feedback"
STAGE_D={STUDIO_OWNER05_CLONE:32*GIB,STUDIO_OWNER05_COMPILE:32*GIB,STUDIO_OWNER05_ORDINARY:16*GIB,STUDIO_OWNER05_PLAY:16*GIB,STUDIO_CACHED_COMPILE:32*GIB,STUDIO_RENDER:16*GIB,STUDIO_PORTABLE:4*GIB,STUDIO_AUTHOR_GRAPH:16*GIB}
ROOT=Path(r"D:\UnwrittenLands\BuildRuntime")

def environment(root=ROOT):
    if root.drive.upper()!="D:":
        raise ValueError("D: build runtime required")
    paths={k:root/name for k,name in {
        "TEMP":"Temp","TMP":"Temp","DOTNET_CLI_HOME":"DotNet",
        "UE-LocalDataCachePath":"DDC","UE-ZenDataPath":"Zen"}.items()}
    for path in paths.values():
        path.mkdir(parents=True,exist_ok=True)
        if path.resolve()!=path or path.is_symlink():raise ValueError("Redirected build runtime path")
    return {**{k:str(v) for k,v in paths.items()},"UE-SharedDataCachePath":"None"}

def estimates(enabled,operation=PACKAGE):
    if operation==PACKAGE:return (C_ESTIMATE,D_ESTIMATE) if enabled else (100*GIB,120*GIB)
    if not enabled or operation not in STAGE_D:raise ValueError("Exact D-only named Studio operation required")
    return C_ESTIMATE,STAGE_D[operation]

def studio_command_operation(args):
    """Infer only from an actually recognized isolated D: editor command.

    The caller still holds worker/registry lock and the storage guard checks
    all reserves. No arbitrary external command or RunUAT can inherit this.
    Build command must already carry a previous DLL and Intermediate/Build;
    otherwise it is not a cache advance and follows conservative package
    preflight. Reviewed native launches must be unattended and offscreen.
    """
    if not args:return PACKAGE
    name=Path(str(args[0])).name.lower()
    switches=[str(x).lower() for x in args[1:]]
    if any(x in switches for x in ("-cook","-stage","-package","-pak","-archive")):return PACKAGE
    if name=="build.bat":
        projects=[str(x).split("=",1)[1] for x in args[1:] if str(x).lower().startswith("-project=")]
        if len(projects)!=1 or "-nohotreloadfromide" not in switches:return PACKAGE
        op=STUDIO_CACHED_COMPILE
    elif name=="unrealeditor-cmd.exe":
        root=Path(r"D:\UnwrittenLands")
        stage=root/"StudioHanamiMeadowSurfaceAuthor01/UnwrittenLands.uproject"
        script=root/"HanamiLeafColorTransferNext/NativeArtOpenSubstrate01.py"
        projects=[Path(str(x)) for x in args[1:] if str(x).lower().endswith(".uproject")]
        scripts=[Path(str(x).split("=",1)[1]) for x in args[1:] if str(x).lower().startswith("-script=")]
        logs=[Path(str(x).split("=",1)[1]) for x in args[1:] if str(x).lower().startswith("-abslog=")]
        required={"-run=pythonscript","-allowcommandletrendering","-renderoffscreen","-unattended"}
        approved_logs={root/"Evidence"/f"studio-hanami-art-open-substrate-{m}-native01.log" for m in ("author","fresh")}
        if projects!=[stage] or scripts!=[script] or len(logs)!=1 or logs[0] not in approved_logs or not required<=set(switches):return PACKAGE
        if not stage.is_file() or stage.resolve()!=stage or not script.is_file() or script.resolve()!=script:return PACKAGE
        with script.open("rb") as f:
            if hashlib.file_digest(f,"sha256").hexdigest()!="3b895d19e61a47b0becd29205972b96c092aa5ddb24837a0b998b98f054bc5d3":return PACKAGE
        return STUDIO_AUTHOR_GRAPH
    elif name=="unrealeditor.exe":
        projects=[str(x) for x in args[1:] if str(x).lower().endswith(".uproject")]
        if len(projects)!=1 or not {"-game","-unattended","-renderoffscreen"}<=set(switches):return PACKAGE
        op=STUDIO_RENDER
    else:return PACKAGE
    project=Path(projects[0].strip('"'))
    base=Path(r"D:\UnwrittenLands")
    if not project.is_absolute() or not project.is_file() or project.resolve()!=project or not project.is_relative_to(base) or project.suffix.lower()!=".uproject":
        return PACKAGE
    # Owner05 cold clone is exclusively a new approved source/asset copy.
    # No previous generated build objects are copied; its reviewed copy ledger
    # binds exact source, content, private headers, and feedback-only decision.
    relative=project.relative_to(base)
    if len(relative.parts)==4 and relative.parts[0]=="HanamiPrivatePreview05Runtime" and relative.parts[2:]==("Project","UnwrittenLands.uproject"):
        root=project.parent.parent
        plan=root/"owner05-clone-plan.json";receipt=root/"studio-copy.json"
        try:
            if any(not x.is_file() or x.resolve()!=x or x.is_symlink() for x in (plan,receipt)):return PACKAGE
            plan_bytes=plan.read_bytes();p=json.loads(plan_bytes);r=json.loads(receipt.read_bytes());src=p["source"]
            if (not re.fullmatch("[a-f0-9]{40}",src) or root.name!=src[:12] or p["status"]!="EXACT_OWNER05_PRIVATE_CLONE_NATIVE_PLAN" or p["root"]!=str(root) or p["project"]!=str(project.parent) or p["content_count"]!=1738 or len(p["private_headers"])!=39 or p["owner_activated"] or p["release"] or r["project"]!=str(project.parent) or not r["clone"]["no_previous_player_data"] or r["clone"]["manifest_sha256"]!=hashlib.sha256(plan_bytes).hexdigest()):return PACKAGE
            if r["source"]==src:
                if r["native_evolution"]["owner05_decision_sha256"]!=p["decision_sha256"]:return PACKAGE
            else:
                # Exact failed Owner05 cold clone, and no general source/path override.
                repair=root/"owner05-repair-plan.json"
                if root!=base/"HanamiPrivatePreview05Runtime/cc5e29667769" or src!="cc5e29667769e5cdf03caedc63b0cc6a01ea0c6b" or root.resolve()!=root or root.is_symlink() or not repair.is_file() or repair.resolve()!=repair or repair.is_symlink():return PACKAGE
                rb=repair.read_bytes();q=json.loads(rb);e=r["native_evolution"]
                original=Path(q["original_copy_receipt_path"])
                if not original.is_relative_to(root) or original==receipt or not original.is_file() or original.resolve()!=original or original.is_symlink():return PACKAGE
                original_bytes=original.read_bytes();before=json.loads(original_bytes)
                if (q["status"]!="EXACT_OWNER05_INCREMENTAL_REPAIR_PLAN" or q["root"]!=str(root) or q["project"]!=str(project.parent) or not re.fullmatch("[a-f0-9]{40}",q["source"]) or q["source"]==src or r["source"]!=q["source"] or q["owner_activated"] or q["release"] or q["content_count"]!=1738 or len(q["private_headers"])!=39 or not re.fullmatch("[a-f0-9]{64}",q["decision_sha256"]) or q["original_clone_plan_sha256"]!=hashlib.sha256(plan_bytes).hexdigest() or q["original_copy_receipt_sha256"]!=hashlib.sha256(original_bytes).hexdigest() or before["source"]!=src or before["project"]!=str(project.parent) or before["clone"]!=r["clone"] or before["native_evolution"]["owner05_decision_sha256"]!=p["decision_sha256"] or e["review_plan_sha256"]!=hashlib.sha256(rb).hexdigest() or e["owner05_decision_sha256"]!=q["decision_sha256"] or e["current_private_header_seals"]!=q["private_headers"]):return PACKAGE
                if not (project.parent/"Intermediate/Build").is_dir():return PACKAGE
        except (OSError,ValueError,KeyError,TypeError):return PACKAGE
        if op==STUDIO_CACHED_COMPILE:return STUDIO_OWNER05_COMPILE
        if op==STUDIO_RENDER and not any(x.startswith("-studiohanamipreview05") for x in switches) and (project.parent/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll").is_file():return STUDIO_OWNER05_ORDINARY
        return PACKAGE
    # Only exact private Studio runtime family, never an arbitrary user
    # repository or a packaging slot. Do not permit owner executable scope.
    relative=project.relative_to(base)
    if len(relative.parts)!=4 or relative.parts[0] not in ("WildwoodStudioV2Runtime","WildwoodStudioRuntime") or relative.parts[2]!="Project":return PACKAGE
    old_dll=project.parent/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll"
    if not old_dll.is_file():return PACKAGE
    if op==STUDIO_CACHED_COMPILE and not (project.parent/"Intermediate/Build").is_dir():return PACKAGE
    return op

def verified_stage(args,operation=PACKAGE):
    if operation==PACKAGE:return operation
    if operation not in (STUDIO_CACHED_COMPILE,STUDIO_RENDER,STUDIO_AUTHOR_GRAPH,STUDIO_OWNER05_COMPILE,STUDIO_OWNER05_ORDINARY) or studio_command_operation(args)!=operation:
        raise ValueError("Exact native command does not match reviewed storage operation")
    return operation

def runtime_allowed(c_free,d_free,c_start):
    return c_free>FLOOR+8*GIB and d_free>FLOOR+8*GIB and max(0,c_start-c_free)<=C_ESTIMATE

def force_local(args):
    result=list(args)
    if not result:return result
    name=Path(str(result[0])).name.lower()
    flags=("-NoUBA","-NoXGE","-NoFASTBuild","-NoSNDBS")
    if name=="build.bat":
        result.extend(x for x in (*flags,"-NoEngineChanges") if x not in result)
    elif name=="runuat.bat":
        for i,a in enumerate(result):
            if str(a).lower().startswith("-ubtargs="):
                result[i]=str(a)+" "+" ".join(x for x in flags if x not in str(a))
                break
        else:result.append("-UbtArgs="+" ".join(flags))
    return result
