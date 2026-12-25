"""Future native diagnostic; requires exact actual compiled source, author/transfer and explicit root slot.
Admission JSON is never auto-created: pin the real successful compiler receipt, current copy,
V3 author/fresh and additive transfer, DLL and actual fixed-EV receipt after these exist.
No compile, package, default setting or player save writes.
"""
import json,math,os,re,sys,time
from pathlib import Path
ROOT=Path(r"D:\UnwrittenLands");REPO=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
import GroundEcologyV3Evidence as E
def read(p):return json.loads(p.read_text(encoding="utf-8-sig"))
def req(ok,msg):E.req(ok,msg)
def pin(S,row):
    p=Path(row["path"]);S.regular(ROOT,p);req(E.sha(p)==row["sha256"],"Exact admitted receipt changed: "+str(p));return p
def main():
    req(len(sys.argv)==3 and sys.argv[1]=="--owner-native-slot-reviewed","Explicit root native admission JSON required")
    os.environ["UNWRITTEN_D_BUILD"]="1";os.environ["PYTHONDONTWRITEBYTECODE"]="1"
    sys.path.insert(0,str(REPO/"Tools"));import Package as P,StudioProject as S,StudioNative as N,psutil
    req(P.D_ONLY and P.ROOT==ROOT,"D-only private admission")
    inp=Path(sys.argv[2]);S.regular(ROOT,inp);adm=read(inp);source=adm["source"];stamp=adm["stamp"]
    req(re.fullmatch(r"[0-9a-f]{40}",source) is not None and source!="af4c65924cc83d877fe37fd9f00a063e15841adb","Must use newly compiled V3/evidence source, never previous af4c DLL")
    req(S.git("rev-parse","HEAD").strip()==source and S.git("status","--porcelain").strip()=="","Exact clean source owner required")
    req(re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9 _.-]{0,60}",stamp) is not None,"Exact native build stamp")
    copy=Path(adm["copy"]);work=copy/"Project";req(copy.parent==ROOT/"WildwoodStudioRuntime" and copy.resolve()==copy and work.resolve()==work,"Actual isolated Studio runtime only")
    receipt=pin(S,adm["copy_receipt"]);req(receipt==copy/"studio-copy.json","Exact copy owner receipt")
    rec=read(receipt);req(rec["source"]==source and S.source_identity(source,work)==rec["source_tree_sha256"],"Actual new combined source tree changed")
    dll=work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll";S.regular(ROOT,dll);req(E.sha(dll)==adm["dll_sha256"],"Actual DLL not exact")
    native=read(pin(S,adm["compiled_native_receipt"]));req(native["source"]==source and native["editor_exit"]==0 and native["editor_dll_sha256"]==adm["dll_sha256"],"Actual successful compiler/DLL receipt absent")
    build=(work/"Intermediate/GenesisBuild.h").read_text();req('Title=TEXT("Studio '+stamp+'")' in build and 'Revision=TEXT("'+source[:8]+'")' in build,"Actual DLL source stamp unavailable")
    for rel,key in (("UnwrittenLands.uproject","project_sha256"),("Config/DefaultEngine.ini","private_renderer_sha256")):req(E.sha(work/rel)==rec[key],"Actual private renderer/project differs")
    for rel,needle in (("Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp","STUDIO_MATERIAL_SHOT"),("Source/UnwrittenLands/Radiance/Raster.cpp","STUDIO_MATERIAL_RENDER_FAMILY"),("Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp","private_ecology_v3_trial")):
        req(needle in (work/rel).read_text(),"Actual compiled V3 evidence source missing")
    a=read(pin(S,adm["v3_author_fresh"]));t=read(pin(S,adm["v3_transfer"]))
    req(a["status"]=="FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER" and a["actual_texture_count"]==18 and a["author"]["exit"]==a["fresh"]["exit"]==0 and a["old_packages_unchanged"],"Actual V3 separate author/fresh proof missing")
    req(t["status"]=="ADDITIVE_TRANSFER_VERIFIED_PENDING_GAMEPLAY_RENDER" and t["target"]==str(work) and t["files"]==a["packages"] and t["native_author_fresh_result_sha256"]==adm["v3_author_fresh"]["sha256"],"Exact V3 additive transfer unavailable")
    req(len(t["files"])==4 and {Path(x["package"]).name for x in t["files"]}=={"M_WildwoodStudioGroundEcologyV3.uasset","MI_WildwoodStudioGroundEcologyV3.uasset","MI_WildwoodStudioGroundEcologyV3WeightsA.uasset","MI_WildwoodStudioGroundEcologyV3WeightsB.uasset"},"Only exact V3 packages admitted")
    for rel,h in t["old_input_package_hashes"].items():req(E.sha(S.regular(work,work/rel))==h,"Old scan/material changed: "+rel)
    for row in t["files"]:req(E.sha(S.regular(work,work/row["package"]))==row["sha256"],"Actual V3 private package changed")
    evr=read(pin(S,adm["fixed_ev_receipt"]));req(evr["status"]=="MEASURED_PHYSICAL_TRANSPORT_DIAGNOSTIC_ONLY" and evr["game_exit"]==0,"Actual fixed EV calibration receipt absent")
    ev=float(evr["transport"]["actual_calibration"]["fixed_ev"]);req(math.isfinite(ev) and -10<=ev<=16,"Actual exposure bound")
    tag=adm["attempt"];req(re.fullmatch(r"v3-material-[a-z0-9-]{1,60}",tag) is not None,"Unique private diagnostic attempt tag")
    result=P.LOG/(source[:8]+"-"+tag+"-result.json");req(not result.exists(),"Existing actual evidence must not be overwritten")
    out={"status":"BLOCKED","source":source,"copy_receipt_sha256":E.sha(receipt),"dll_sha256":E.sha(dll),"admission_sha256":E.sha(inp),"fixed_ev":ev,"arms":{},"release_eligible":False,"publication_authority":False}
    # All four arms share exact source/DLL, world, fixed exposure and private
    # renderer settings; only actual selected material / diagnostic buffer differ.
    common=["-game","-unattended","-RenderOffscreen","-WaymarkTest","-WayfinderReview","-WildwoodStudioProject","-WildwoodStudioCoverage","-StudioMaterialMatched","-StudioLightingReadback","-StudioCC0Production","-WildwoodStudioGroundTrial","-StudioReferenceVolume","-StudioLightTransport=baseline",f"-StudioFixedEV={ev:.7g}","-StudioSeatWitness","-SaveToUserDir","-ForceRes","-ResX=1280","-ResY=720","-Windowed","-NoSplash","-NoSound"]
    with P.lock("worker"):
      try:
        req(not P.playing() and not N.foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),"Native owner occupied");P.preflight();P.write(result,out)
        for mode in E.ARMS:
            req(not P.playing() and not N.foreign_native(),"Native owner occupied")
            name=source[:8]+"-"+tag+"-"+mode;profile=ROOT/"Tests"/("WayfinderTest-Studio-Coverage-"+name);game=P.LOG/("studio-native-"+name+"-Game.log");process=P.LOG/("studio-native-"+name+"-Game.process.log")
            req(not any(p.exists() for p in (profile,game,process)),"Fresh isolated diagnostic profile");profile.mkdir()
            flags=[] if mode=="V1" else ["-StudioGroundEcologyV3"]
            if mode.startswith("Weights"):flags.append("-StudioGround"+mode)
            args=[P.UE/"Engine/Binaries/Win64/UnrealEditor.exe",work/"UnwrittenLands.uproject","/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode?WildwoodStudio01",*common,*flags,f"-UserDir={profile}",f"-ABSLOG={game}"]
            begin=time.monotonic();last=begin;done=False
            with process.open("xb") as stream:
              child=P.start_phase(args,stream);owner=psutil.Process(child.pid)
              try:
                while child.poll() is None:
                    if P.playing(review_pid=child.pid) or N.foreign_native(owner):raise RuntimeError("Other actual native/owner game appeared")
                    if time.monotonic()-begin>720:raise RuntimeError("Bounded actual three-scene diagnostic deadline")
                    if time.monotonic()-last>10:P.preflight();last=time.monotonic()
                    raw=game.read_text(errors="replace") if game.exists() else ""
                    if "STUDIO_COVERAGE FAIL" in raw or "Fatal error" in raw:raise RuntimeError("Actual native material diagnostic failed")
                    if "STUDIO_MATERIAL_SHOT scene=Raised shot=GroundShifted" in raw and all((profile/"Saved/Screenshots"/("StudioCoverage"+s+q+".png")).is_file() for s in E.SCENES for q in E.SHOTS):
                        try:
                            images={s+q:E.image(profile/"Saved/Screenshots"/("StudioCoverage"+s+q+".png")) for s in E.SCENES for q in E.SHOTS}
                        except (OSError,ValueError):time.sleep(.25);continue
                        time.sleep(.75)
                        req(images=={s+q:E.image(profile/"Saved/Screenshots"/("StudioCoverage"+s+q+".png")) for s in E.SCENES for q in E.SHOTS},"Actual screenshot not settled")
                        done=True;break
                    time.sleep(.4)
              finally:
                if child.poll() is None:N.stop_owned(child,owner)
            req(done,"Actual owned partial three-scene route incomplete")
            raw=game.read_text(errors="replace");proof=E.parse_arm(raw,profile,mode,source,stamp,ev)
            proof.update(intentional_owned_stop=True,actual_exit_code=child.returncode,seconds=round(time.monotonic()-begin,3),actual_game_log_sha256=E.sha(game),profile=str(profile))
            out["arms"][mode]=proof;req(E.sha(dll)==adm["dll_sha256"] and E.sha(receipt)==adm["copy_receipt"]["sha256"],"Actual DLL/copy owner changed")
            P.write(result,out)
        out.update(E.compare(out["arms"]))
      except BaseException as exc:out.update(status="BLOCKED",error=repr(exc));raise
      finally:P.write(result,out)
if __name__=="__main__":main()
