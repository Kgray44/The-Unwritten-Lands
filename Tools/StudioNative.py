"""Owner-coordinated editor build/play proof of the *independent* Studio copy.

Never runs on import or changes the normal package registry. Full native work
requires the global worker lease, real owner idle state, and exact copy receipt.
"""
from __future__ import annotations
import argparse,hashlib,json,math,os,re,struct,subprocess as sp,time,sys
from pathlib import Path
import psutil
from StudioProject import ROOT,REPO,PROJECT_ROOT,regular,git,sha,source_identity

IMAGES=("StudioBeforeSelection","StudioConfirm","StudioArrival","StudioWalked",
        "StudioLeaveConfirm","StudioReturnConfirm","StudioReentered")

def inspect(log,profile,commit,attempt,exit_code):
    if exit_code!=0:raise RuntimeError("Actual Studio game exit failed")
    data=log.read_text(encoding="utf8",errors="replace")
    stamps=re.findall(r"GENESIS_BUILD ([^\r\n]*)",data)
    if stamps!=[f"Studio {attempt} revision={commit[:8]}"]:raise RuntimeError("Actual executable source stamp mismatch")
    if "LogExit: Exiting." not in data or re.search(r"STUDIO_(?:REVIEW FAIL|WORLD refused|ART failed)|Fatal error|Ensure condition|Failed to compile Material",data):
        raise RuntimeError("Studio actual route failed or lacks terminal log")
    worlds=re.findall(r"STUDIO_WORLD ready=1 version=1 seed=([a-f0-9]+) digest=([a-f0-9]+) mesh_vertices=(\d+) triangles=(\d+) water_triangles=(\d+)",data)
    if len(worlds)!=2 or worlds[0]!=worlds[1] or worlds[0][0]!="57494c44574f4f44" or worlds[0][2]!="263169" or worlds[0][3]!="524288" or int(worlds[0][4])<=0:
        raise RuntimeError("Exact new terrain/collision/water receipt absent or differs on re-entry")
    wind=re.findall(r"STUDIO_WIND_OWNER phase=(\d+) actual_subsystem=1 amplitude=([.\d]+) wind_mps=([.\d]+)",data)
    if [phase for phase,amp,speed in wind]!=["1","3"] or any(not math.isfinite(float(amp)) or not math.isfinite(float(speed)) or float(amp)<0 or (float(speed)>.05 and float(amp)<=0) for phase,amp,speed in wind):
        raise RuntimeError("Native wind provider must resolve after rendering each real visit")
    walks=re.findall(r"STUDIO_REVIEW walked_cm=([\d.]+)",data)
    if len(walks)!=1 or float(walks[0])<200 or data.count("STUDIO_REVIEW_LOCAL PASS menu_travel=1 real_walk=1 no_saves=1 return=1 reentry=1")!=1:
        raise RuntimeError("Actual walking and return verification absent")
    if f"STUDIO_REVIEW reentry digest={worlds[0][1]} new_world=1 saves=0" not in data:
        raise RuntimeError("Re-entry identity/save receipt absent")
    if list((profile/"Saved/SaveGames").glob("*.sav")):raise RuntimeError("Studio unexpectedly wrote journey saves")
    # Authored forest tile source and actual physical seat/ID receipt required,
    # not simply a successful material/terrain fixture.
    tiles=re.findall(r"STUDIO_ART tile=(-?\d+),(-?\d+) canopy=([01]) placements=(\d+)",data)
    for layer in ("0","1"):
        if not any(t[2]==layer and int(t[3])>0 for t in tiles):raise RuntimeError("Actual forest layer was not rendered")
    if "STUDIO_ART_TILE" not in data:raise RuntimeError("Missing native art owner receipt")
    sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
    from ArtEvidence import inspect_art
    art=inspect_art(data)
    if art["repeat_visits"]<1:raise RuntimeError("Native art re-entry identity was not witnessed")
    images={}
    for name in IMAGES:
        path=regular(profile,profile/"Saved/Screenshots"/(name+".png"))
        with path.open("rb") as f:header=f.read(24)
        if header[:8]!=b"\x89PNG\r\n\x1a\n" or header[12:16]!=b"IHDR":raise RuntimeError("Invalid native PNG")
        w,h=struct.unpack(">II",header[16:24])
        if (w,h)!=(1280,720) or path.stat().st_size<8192:raise RuntimeError("Incorrect actual frame dimensions")
        images[name]={"width":w,"height":h,"sha256":sha(path),"file":str(path)}
    if len({x["sha256"] for x in images.values()})!=len(images):raise RuntimeError("Duplicate native frames")
    return {"status":"LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW","source":commit,"terrain_digest":worlds[0][1],
            "walk_cm":float(walks[0]),"actual_tile_records":len(tiles),"wind_owner":[{"phase":int(p),"amplitude":float(a),"wind_mps":float(w)} for p,a,w in wind],"native_art":art,"images":images,
            "saved_journey_authority":False,"package_built":False}

def foreign_native(owned=None):
    for p in psutil.process_iter(["name"]):
        name=(p.info["name"] or "").lower()
        if name not in {"unrealeditor.exe","unrealeditor-cmd.exe","shadercompileworker.exe","unrealbuildtool.exe","automationtool.exe"}:continue
        try:
            if owned is not None and (p.pid==owned.pid or any(x.pid==owned.pid for x in p.parents())):continue
            return True
        except psutil.NoSuchProcess:continue
        except (psutil.AccessDenied,OSError):return True
    return False

def stop_owned(child,owner):
    if child.poll() is not None:return
    children=owner.children(recursive=True)
    for p in reversed(children):
        try:p.terminate()
        except psutil.NoSuchProcess:pass
    child.terminate()
    _,alive=psutil.wait_procs(children+[owner],timeout=10)
    for p in alive:
        try:p.kill()
        except psutil.NoSuchProcess:pass
    child.wait(timeout=10)

def monitored(P,args,log,timeout):
    with log.open("xb") as out:
        child=P.start_phase(args,out)
        owner=psutil.Process(child.pid);start=time.monotonic();last=start
        try:
            while child.poll() is None:
                if P.playing(review_pid=child.pid) or foreign_native(owner):
                    raise RuntimeError("Owner play or other native process appeared; yielding own exact phase")
                now=time.monotonic()
                if now-start>timeout:raise RuntimeError("Bounded native phase deadline exceeded")
                if now-last>10:P.preflight();last=now
                try:child.wait(timeout=1)
                except sp.TimeoutExpired:pass
        except BaseException:
            stop_owned(child,owner);raise
        return child.returncode,round(time.monotonic()-start,3)

def qualify(commit,attempt,copy_root=None):
    if git("rev-parse","HEAD").strip()!=commit or git("status","--porcelain"):raise RuntimeError("Clean exact source required")
    copy=Path(copy_root) if copy_root else PROJECT_ROOT/commit[:12]
    if not copy.is_absolute() or copy.parent!=PROJECT_ROOT or copy.resolve()!=copy:raise RuntimeError("Exact isolated Studio copy root required")
    receipt=regular(copy,copy/"studio-copy.json");record=json.loads(receipt.read_text())
    if copy.name!=commit[:12]:
        repair=record.get("repair",{})
        if copy.name!=repair.get("origin_source",repair.get("previous_source",""))[:12] or not re.fullmatch("[a-f0-9]{40}",repair.get("previous_source","")):
            raise RuntimeError("Exact repaired Studio lineage required")
        archived=copy/"source-repair-history"/(repair["previous_source"][:12]+"--"+commit[:12])/"studio-copy.before.json"
        if sha(regular(copy,archived))!=repair.get("previous_copy_receipt_sha256"):raise RuntimeError("Prior Studio receipt changed")
    work=copy/"Project"
    if record.get("source")!=commit or Path(record.get("project",""))!=work or record.get("package_built") is not False or record.get("saved_journey_authority") is not False:
        raise RuntimeError("Exact isolated project copy receipt mismatch")
    for rel,field in (("UnwrittenLands.uproject","project_sha256"),("Config/DefaultEngine.ini","private_renderer_sha256")):
        if sha(regular(work,work/rel))!=record[field]:raise RuntimeError("Project copy changed")
    if source_identity(commit,work)!=record["source_tree_sha256"]:raise RuntimeError("Exact copied source tree changed")
    tag=f"{commit[:8]}-{attempt}"
    result=ROOT/"Evidence"/f"studio-native-{tag}-result.json"
    compile_log=ROOT/"Evidence"/f"studio-native-{tag}-Editor.log"
    game_log=ROOT/"Evidence"/f"studio-native-{tag}-Game.log"
    process_log=ROOT/"Evidence"/f"studio-native-{tag}-Game.process.log"
    profile=ROOT/"Tests"/f"WayfinderTest-Studio-{tag}"
    if any(p.exists() for p in (result,compile_log,game_log,process_log,profile)):raise RuntimeError("Fresh proof identity required")
    os.environ["UNWRITTEN_D_BUILD"]="1"
    import Package as P
    def player_window():
        if P.playing() or foreign_native():raise RuntimeError("Owner or native worker active")
    P.player_window=player_window
    out={"status":"BLOCKED","source":commit,"project":str(work),"profile":str(profile),
         "runtime":"editor_game","publication_authority":False,"copy_receipt_sha256":sha(receipt)}
    with P.lock("worker"):
        player_window();P.preflight()
        if P.ACTIVE.exists() or P.PENDING.exists():raise RuntimeError("Canonical worker receipt active")
        P.write(result,out)
        try:
            stamp=work/"Intermediate/GenesisBuild.h"
            stamp.parent.mkdir(exist_ok=True)
            material=f'#pragma once\nnamespace Genesis::RunningBuild {{ inline constexpr auto Title=TEXT("Studio {attempt}"); inline constexpr auto Revision=TEXT("{commit[:8]}"); }}\n'
            if stamp.exists() and stamp.read_text()!=material:raise RuntimeError("Prior build stamp belongs to a different proof")
            if not stamp.exists():stamp.write_text(material,encoding="ascii",newline="\n")
            out.update(status="RUNNING");P.write(result,out)
            ec,etime=monitored(P,[P.UE/"Engine/Build/BatchFiles/Build.bat","UnwrittenLandsEditor","Win64","Development",f"-Project={work/'UnwrittenLands.uproject'}","-MaxParallelActions=2","-NoHotReloadFromIDE"],compile_log,2700)
            out.update(editor_exit=ec,editor_seconds=etime);P.write(result,out)
            if ec!=0 or "Result: Succeeded" not in compile_log.read_text(errors="replace"):raise RuntimeError("Actual native compile failed")
            dll=regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll")
            out["editor_dll_sha256"]=sha(dll)
            profile.mkdir()
            args=[P.UE/"Engine/Binaries/Win64/UnrealEditor.exe",work/"UnwrittenLands.uproject",
                  "/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode",
                  "-game","-unattended","-RenderOffscreen","-WaymarkTest","-WayfinderReview",
                  "-WildwoodStudioProject","-WildwoodStudioReview","-SaveToUserDir",f"-UserDir={profile}",
                  "-ForceRes","-ResX=1280","-ResY=720","-Windowed","-NoSplash","-NoSound",f"-ABSLOG={game_log}"]
            ec,gtime=monitored(P,args,process_log,900)
            out.update(game_exit=ec,game_seconds=gtime);P.write(result,out)
            if sha(dll)!=out["editor_dll_sha256"]:raise RuntimeError("Editor artifact changed")
            out.update(inspect(game_log,profile,commit,attempt,ec));P.write(result,out)
        except BaseException as exc:
            out.update(status="FAIL",error=str(exc));P.write(result,out);raise
    return out

def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument("--qualify",action="store_true",required=True)
    parser.add_argument("--sha",required=True);parser.add_argument("--attempt",required=True)
    parser.add_argument("--owner-native-slot-reviewed",action="store_true",required=True)
    parser.add_argument("--copy-root",help="Explicit retained Studio project after verified narrow source repair")
    a=parser.parse_args()
    if not re.fullmatch("[a-f0-9]{40}",a.sha) or not re.fullmatch("[a-z0-9-]{1,24}",a.attempt):raise ValueError("Exact source and bounded attempt required")
    print(json.dumps(qualify(a.sha,a.attempt,a.copy_root),indent=2))
if __name__=="__main__":main()
