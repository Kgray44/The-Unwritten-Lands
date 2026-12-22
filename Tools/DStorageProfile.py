"""Explicit owner-selected D-focused package profile. Default queue is unchanged."""
from pathlib import Path
import os
import shutil
import subprocess as sp

GIB=1<<30
FLOOR=30*GIB
# Redirected bulk project, cache and temp outputs are on D:. Reserve a
# conservative additional 16 GiB for unavoidable installed-tool/OS writes
# on C: and monitor the actual debit before continuing heavy work.
C_ESTIMATE=16*GIB
D_ESTIMATE=120*GIB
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

def estimates(enabled):
    return (C_ESTIMATE,D_ESTIMATE) if enabled else (100*GIB,120*GIB)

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
