"""Explicit owner-selected D-focused package profile. Default queue is unchanged."""
from pathlib import Path
import os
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
STAGE_D={STUDIO_CACHED_COMPILE:32*GIB,STUDIO_RENDER:16*GIB,STUDIO_PORTABLE:4*GIB,STUDIO_AUTHOR_GRAPH:16*GIB}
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
    if operation not in (STUDIO_CACHED_COMPILE,STUDIO_RENDER,STUDIO_AUTHOR_GRAPH) or studio_command_operation(args)!=operation:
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
