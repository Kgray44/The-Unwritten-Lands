"""One isolated, new-only native crown author. Never writes to the playable project."""
import argparse
import hashlib
import io
import json
import zipfile
from pathlib import Path
import re
import subprocess as sp
import sys

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools"))
import Package
import UnrealLease

# The original artist's offline generators are kept in the corresponding
# worktree revisions. Export only the Python sources for this experiment.
SETS={
    "Shoulder":("625ac8d453cb12652efe1cbae209ce2f9a7e37be",
                ["MI_SugarMaple_Reach","M_SugarMaple"],["Reach"]),
    "Palmate":("035075e95de09980e0489e2102cdf1dcbfd78f90",
               ["MI_SugarMaple_Vault","M_SugarMaple"],["Vault"]),
    "SugarLift":("f9e157d1e8aaf6350c1f4f233b57c7d5749ae75e",
                 ["MI_SugarMaple_Vault","M_SugarMaple"],["Vault"]),
    "Mantle":("3b3d8be1787678c2be4973debb8d0d8253893fe2",
              ["MI_RedSpruceC_Spire","M_RedSpruceC","T_RedSpruce_Shoots"],["Pennon","Drape","Saddle"]),
}
ART=Path("Content/UnwrittenLands/Verdant/Arbor")
BOUGH=ART.parent/"Bough"
PHASE=Path("Tools/Verdant/OrdinalMaple.py")
LIB="Tools/Verdant/Arbor"
VERIFY="Tests/Verdant/Arbor/Verify.py"


def git(*args):
    return sp.check_output(["git",*args],cwd=ROOT)


def inputs(names,library=ART):
    result={}
    for name in names:
        key=library/(name+".uasset")
        data=(ROOT/key).read_bytes()
        ref=git("cat-file","blob","HEAD:"+key.as_posix()).decode().splitlines()
        if ref!=["version https://git-lfs.github.com/spec/v1",
                 "oid sha256:"+hashlib.sha256(data).hexdigest(),"size "+str(len(data))]:
            raise ValueError("unverified dependency "+name)
        result[key]=data
    return result


def mesh_inputs(arm):
    pin,names,_=SETS[arm]
    parts=inputs(names)
    archive=git("archive","--format=zip",pin,"--",LIB,VERIFY,"Tools/Landscape/Flora.py")
    with zipfile.ZipFile(io.BytesIO(archive)) as files:
        for file in files.namelist():
            if file.endswith(".py") and (file in (VERIFY,"Tools/Landscape/Flora.py") or
                                         (Path(file).parent==Path(LIB) and Path(file).stem.isidentifier())):
                parts[Path(file)]=files.read(file)
    if not all(Path(k) in parts for k in (LIB+"/AuthorSpruce.py",VERIFY,"Tools/Landscape/Flora.py")):
        raise ValueError("incomplete author")
    if sum(map(len,parts.values()))>64<<20:
        raise ValueError("oversize source set")
    return parts


def prepare(folder,arm):
    if arm=="OrdinalMaple":
        parts=inputs(["M_SunleafMaple"],BOUGH)
        parts[PHASE]=git("cat-file","blob","HEAD:"+PHASE.as_posix())
        if parts[PHASE]!=(ROOT/PHASE).read_bytes():
            raise ValueError("Uncommitted material author")
    else:
        parts=mesh_inputs(arm)
    folder.mkdir()
    for key,data in parts.items():
        file=folder/key
        file.parent.mkdir(exist_ok=True,parents=True)
        with file.open("xb") as out:
            out.write(data)
    project=folder/"ArborAuthor.uproject"
    plugins=["GeometryScripting","PythonScriptPlugin","EditorScriptingUtilities"]
    project.write_text(json.dumps(dict(FileVersion=3,EngineAssociation="5.9",
        Plugins=[dict(Name=n,Enabled=True) for n in plugins]+[dict(Name="AndroidFileServer",Enabled=False)])))
    return project


def run(arm,job):
    if not re.fullmatch(r"Arbor[0-9]+[A-Z]",job) or Path.cwd()!=ROOT:
        raise ValueError("Run at the project root with a fresh Arbor number and letter")
    folder=Package.ROOT/"Tests"/job
    log=Package.LOG/(job+".log")
    editor=Package.UE/"Engine/Binaries/Win64/UnrealEditor.exe"
    if not editor.is_file() or log.exists() or folder.exists():
        raise ValueError("missing editor or occupied trial")
    budget=(12<<30,6<<30)
    UnrealLease.reserve(*budget)
    if UnrealLease.busy(profiling=True):
        return 75
    project=prepare(folder,arm)
    ordinal=arm=="OrdinalMaple"
    script=folder/PHASE if ordinal else folder/LIB/"AuthorSpruce.py"
    option="-OrdinalMapleAuthor" if ordinal else "-Arbor"+arm
    # Unreal parses the script path separately from the process argument.
    cmd=[str(editor),str(project),"/Engine/Maps/Entry","-unattended",option,
         "-RenderOffscreen","-NoSplash","-NoLiveCoding","-NoP4","-NoSound","-NoRestoreOpenAssets",
         "-NoSourceControl","-NoAutoRecompile","-NoThrottling","-NoCompile","-NoShaderWorkerDebug",
         "-ABSLOG="+str(log),"-ExecutePythonScript="+str(script)]
    code=UnrealLease.run("core",job,*budget,cmd)
    if code:
        return code
    if ordinal:
        for key,data in inputs(["M_SunleafMaple"],BOUGH).items():
            if (folder/key).read_bytes()!=data:
                raise ValueError("Source maple changed")
        fresh=folder/BOUGH/"M_OrdinalMaple.uasset"
        stamp="ORDINAL_MAPLE saved=/Game/UnwrittenLands/Verdant/Bough/M_OrdinalMaple slot=0 inputs=3 source="
        text=log.read_text(errors="replace")
        if (text.count(stamp)!=1 or text.count("LogExit: Exiting")!=1 or
                re.search(r"Ensure condition failed|: Error:|Failed to compile Material",text) or
                set((folder/"Content").rglob("*.uasset"))!={folder/key,fresh} or
                not 0<fresh.stat().st_size<2**20):
            raise ValueError("Unverified isolated material")
        print("OrdinalMaple",hashlib.sha256(fresh.read_bytes()).hexdigest())
        return 0
    _,names,forms=SETS[arm]
    for key,data in inputs(names).items():
        if (folder/key).read_bytes()!=data:
            raise ValueError("author changed original material")
    expected=set(names)|{"SM_"+arm+"_"+f for f in forms}
    if {f.stem for f in (folder/ART).glob("*.uasset")}!=expected:
        raise ValueError("unexpected mesh set")
    return sp.call([sys.executable,"-B",str(folder/VERIFY),"--author",str(log),str(folder/ART)])


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("arm",choices=[*SETS,"OrdinalMaple"])
    cli.add_argument("job")
    args=cli.parse_args()
    sys.exit(run(args.arm,args.job))
