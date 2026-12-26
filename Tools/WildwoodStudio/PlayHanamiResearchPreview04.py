"""Owner04 isolated feedback launcher. No fixture, automated controls, or activation absent exact review."""
from pathlib import Path
import argparse,hashlib,json,os,re,subprocess,sys
R=Path(r"D:\UnwrittenLands");E=R/"Evidence";P=R/"StudioHanamiResearchProfiles/Hanami-PrivatePreview04-Owner"
MAP="6dce4aeef9481034e5c407a3cc8127b493a815cffebb3d1279abce1997098e75"
PRIOR_SOURCE="c3fb6736ef5c4ba2deda385477d33becb64048b1"
def req(x,m):
 if not x:raise RuntimeError(m)
def sha(p,kind="sha256"):
 req(p.is_file() and p.resolve()==p and not p.is_symlink(),"Exact file "+str(p))
 with p.open("rb")as f:return hashlib.file_digest(f,kind).hexdigest()
def pin(p,h):req(re.fullmatch("[a-f0-9]{64}",h) and sha(p)==h,"Exact proof "+str(p));return p
def canon(v):return json.dumps(v,sort_keys=True,indent=2).encode()
def j(p):return json.loads(p.read_bytes())
def evidence(row):
 p=Path(row["path"]);req(p.is_relative_to(E) and p.resolve()==p,"Exact private evidence");return pin(p,row["sha256"])
def immutable(p,b):
 req(p.is_relative_to(P),"Isolated profile")
 if p.exists():req(p.is_file() and p.read_bytes()==b,"Existing private receipt differs")
 else:
  with p.open("xb")as f:f.write(b)
def retained(C):
 names=("latest.json","lantern-preview.json","Play.cmd","Play.ps1","PlayHanamiResearchPreview.cmd","PlayHanamiResearchPreview03.cmd","PlayLanternPreview.cmd","PlayLanternPreview.ps1","PlayWildwoodStudioPreview.cmd","WildwoodStudioRuntime/4c4c6c07dada/studio-copy.json","WildwoodStudioRuntime/4c4c6c07dada/Project/Binaries/Win64/UnrealEditor-UnwrittenLands.dll","WildwoodStudioRuntime/a724ed927c96/studio-copy.json","WildwoodStudioRuntime/a724ed927c96/Project/Binaries/Win64/UnrealEditor-UnwrittenLands.dll")
 d={str(R/n):sha(R/n) for n in names}
 for q in (C/"studio-copy.json",C/"Project/Binaries/Win64/UnrealEditor-UnwrittenLands.dll"):d[str(q)]=sha(q)
 for loc in (R/"StudioPlayerProfile",R/"StudioPlayerProfileV2",R/"StudioHanamiResearchProfiles/Hanami-PrivatePreview02-Owner",R/"StudioHanamiResearchProfiles/Hanami-PrivatePreview03-Owner",P):
  for q in(loc/"Saved/SaveGames").rglob("*"):
   if q.is_file():d[str(q)]=sha(q)
 return d
def inspect(a):
 req(a.approval.is_relative_to(E) and a.approval.resolve()==a.approval,"Exact private root review")
 o=j(pin(a.approval,a.approval_sha));req(o["status"]=="ROOT_REVIEWED_HANAMI_PREVIEW04_OWNER_BUILD" and o["scope"]=="PRIVATE_FEEDBACK_ONLY" and o["mask"]==2447 and o["no_save"] and o["live_climate"] and o["calibrated_live"] and o["shared_sward_follow"] and o["natural_inlet"] and o["meadow_relief"] and o["rock_moss"] and not o["bracken_d"] and not o["release_eligible"] and not o["publication_authority"],"Exact fixed feedback recipe")
 src=o["source"];req(re.fullmatch("[a-f0-9]{40}",src),"Final exact native revision")
 C=R/"HanamiPrivatePreview04Runtime"/src[:12];W=C/"Project"
 c=j(pin(C/"studio-copy.json",o["copy_sha256"]));req(c["source"]==src and c["project"]==str(W) and not c.get("package_built",False),"Exact frozen distinct runtime")
 dll=pin(W/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll",o["dll_sha256"])
 pin(W/"UnwrittenLands.uproject",c["project_sha256"]);pin(W/"Config/DefaultEngine.ini",c["private_renderer_sha256"])
 header=pin(W/"Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview04OwnerPrivate.h",o["private_header_sha256"])
 decision=evidence(o["research_decision"]);d=j(decision);dh=sha(decision,"sha1")
 req(('TEXT("'+dh+'")').encode() in header.read_bytes(),"Exact compiled owner04 decision")
 req(d["status"]=="ROOT_REVIEWED_HANAMI_PREVIEW04_FEEDBACK_RESEARCH" and d["feedback_access_reviewed"] and d["fixture_source"]==PRIOR_SOURCE and d["geometry_digest"]=="ef95cfb9" and d["water_source_sha1"]=="883973368DF7A46EC57C16D1F9A4AC8F87D69941" and d["mask"]==2447 and d["actual_physical_qualification"] and d["actual_cache_range_qualification"] and d["actual_grass_root_qualification"] and d["actual_moss_material_qualification"] and not d["release_eligible"] and not d["publication_authority"] and not d["final_visual_accepted"] and not d["final_frame_pacing_accepted"] and d["known_limitations"],"Actual reviewed feedback only, no final art/performance claim")
 fixture=j(evidence(d["prior_native"]));req(fixture["source"]==PRIOR_SOURCE and fixture["actual_game_exit"]==0 and fixture["retention_before"]==fixture["retention_after"] and not fixture["release_eligible"],"Actual exact terminal independent candidate")
 pin(Path(fixture["actual_log"]),fixture["actual_log_sha256"])
 observed=fixture["actual"]["independent_feature_evidence"]
 required=("grouped_physical_and_walks","physical_inlet_and_meadow","composite_calibrated_actual_lighting","cached_lighting_actual_range","rich_map_composite","sward_follow","actual_moss_mode6","actual_async_sward_plan")
 req(all(k in observed for k in required),"Exact current independently positive physical and source gates")
 phys=observed["physical_inlet_and_meadow"];req(phys["inlet"]["geometry_digest"]==phys["meadow"]["geometry_digest"]=="ef95cfb9" and phys["inlet"]["contacts"]=="66" and phys["meadow"]["native_contacts"]=="9","Exact actual physical terrain")
 req(observed["cached_lighting_actual_range"]["render"] and all(q["safe"]=="1" and q["unsafe_count"]=="0" for q in observed["cached_lighting_actual_range"]["render"]),"Actual safe renderer cache range")
 req(observed["rich_map_composite"]["shared_sward"]["actual_rows"] and observed["sward_follow"]["follow_commits"],"Actual source rows and follow; owner GPU readback never inferred")
 for row in d["actual_research_proofs"]:evidence(row)
 req(d["actual_research_proofs"],"Separate actual visual and physical review")
 inv={p.relative_to(W).as_posix():p.stat().st_size for p in(W/"Content").rglob("*")if p.is_file()}
 req(len(inv)==o["content_count"]==1647 and hashlib.sha256(canon(inv)).hexdigest()==o["content_map"]==MAP,"Exact content inventory map")
 for phase,status in (("compile","ACTUAL_EDITOR_COMPILE_ONLY_PASS"),("route","LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW")):
  row=o["normal_receipts"][phase];v=j(evidence(row));req(v["source"]==src and v["status"]==status and v["editor_exit"]==0 and v["editor_dll_sha256"]==o["dll_sha256"] and v["copy_receipt_sha256"]==o["copy_sha256"] and (phase=="compile" or v["game_exit"]==0),"Exact current ordinary "+phase);evidence(dict(path=row["raw_path"],sha256=row["raw_sha256"]))
 required_receipts={"StudioYoshinoReceipt.json":"c0b8e2840dfc1ca6ef68d7a309872c3f7d3c35a69c2d8b23ba4583e402e12318","StudioHanamiPetalReceipt.json":"c3d9f9c8409a166a1df55a5262075ebd7eceac499c513abe8a00318a6ce47588","StudioSharedSwardAdmission.json":"8f53158bf4d2cea8c348628329843a64a88f22a5359fa4da67ee0470c89a103c"}
 rows=o["private_profile_receipts"];req(len(rows)==len(required_receipts) and {r["name"]:r["sha256"] for r in rows}==required_receipts,"Exact private profile receipts, no Bracken D")
 for row in rows:evidence(row)
 pin(W/"Content/Foundry/StudioTerrain/HanamiGroundAntiRepeat3m/M_HanamiGroundAntiRepeat3m.uasset","41596c4e9f480bef69109fa4e215994f3c6ceb19b193468bb3dfff6754c01ee6")
 pin(W/"Content/Foundry/StudioTerrain/HanamiRockMossFinish/M_HanamiRockMossFinish.uasset","450c2503b0c2ba5055c6943dd0c617c48d68b8f930310ec87cb5425c49bbdd93")
 if a.launch:
  sm=j(evidence(o["attended_smoke"]));req(sm["source"]==src and sm["dll_sha256"]==o["dll_sha256"] and sm["copy_sha256"]==o["copy_sha256"] and sm["actual_user_control"] and sm["actual_return_reentry"] and sm["actual_no_ordinary_save_mutation"] and sm["actual_game_exit"]==0 and sm["feedback_playable_reviewed"] and sm["actual_live_light_restore"] and sm["actual_terrain_digest"]=="ef95cfb9" and sm["actual_grass_owner_upload"] and not sm["final_visual_accepted"] and not sm["final_frame_pacing_accepted"],"Exact same-build real two-entry attended feedback smoke")
 manifest="\n".join(("HANAMI_PRIVATE_PREVIEW04_REVIEWED_OWNER",src,sha(dll,"sha1"),o["copy_sha256"],MAP,"2447",dh,o["research_decision"]["sha256"],sha(C/"studio-copy.json","sha1"))).encode()
 req(manifest.count(b"\n")==8 and not manifest.endswith(b"\n"),"Exact native manifest")
 return o,C,W,decision,manifest
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument("--approval",type=Path,required=True);p.add_argument("--approval-sha",required=True);g=p.add_mutually_exclusive_group(required=True);g.add_argument("--inspect",action="store_true");g.add_argument("--owner-smoke",action="store_true");g.add_argument("--launch",action="store_true");p.add_argument("--smoke-attempt");a=p.parse_args()
 req((a.owner_smoke and a.smoke_attempt and re.fullmatch("[a-z0-9-]{1,24}",a.smoke_attempt)) or (not a.owner_smoke and not a.smoke_attempt),"Fresh explicit smoke label")
 o,C,W,decision,manifest=inspect(a)
 if a.inspect:print(json.dumps(dict(status="EXACT_REVIEWED_PREVIEW04_OWNER_READ_ONLY_READY",source=o["source"],profile=str(P),native=False,release=False)));return
 sys.dont_write_bytecode=True;sys.path.insert(0,str(Path(__file__).resolve().parents[1]));os.environ["UNWRITTEN_D_BUILD"]="1"
 import DStorageProfile as Storage,Package as Worker,StudioNative as Native
 req(Worker.D_ONLY and Worker.ROOT==R,"D-only worker")
 def idle():req(not Worker.playing() and not Native.foreign_native() and not Worker.ACTIVE.exists() and not Worker.PENDING.exists() and not(R/"gaming-mode.gate").exists(),"Owner/native/gaming active")
 with Worker.lock("worker"):
  idle();Worker.preflight();req(inspect(a)==(o,C,W,decision,manifest),"Exact under-lock review");before=retained(C)
  P.mkdir(parents=True,exist_ok=True);req(P.resolve()==P and not P.is_symlink(),"Distinct private profile")
  for row in o["private_profile_receipts"]:immutable(P/row["name"],evidence(row).read_bytes())
  immutable(P/"HanamiPreview04-reviewed-research.json",decision.read_bytes());immutable(P/"HanamiPreview04.manifest",manifest)
  flags=["-game","-StudioHanamiPreview04","-WildwoodStudioProject","-SaveToUserDir","-StudioCC0Production","-WildwoodStudioGroundTrial","-StudioSeatWitness","-StudioBiomePopulationTrial",f"-UserDir={P}",f"-StudioHanamiPreview04ManifestSHA1={sha(P/'HanamiPreview04.manifest','sha1')}","-Windowed","-NoSplash"]
  if a.owner_smoke:
   logs=P/"Saved/Logs";logs.mkdir(parents=True,exist_ok=True);log=logs/("HanamiPreview04Smoke-"+a.smoke_attempt+".log");receipt=E/f"hanami-preview04-{o['source'][:8]}-{a.smoke_attempt}-actual-runtime.json";req(not log.exists() and not receipt.exists(),"Fresh smoke");flags.extend(("-StudioHanamiPreview04Smoke",f"-ABSLOG={log}"))
  editor=Path.home()/"Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe";req(editor.is_file(),"Installed UE5.9")
  env={**os.environ,**Storage.environment()};idle();proc=subprocess.Popen([str(editor),str(W/"UnwrittenLands.uproject"),"/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode",*flags],cwd=W,env=env)
  print(json.dumps(dict(status="ATTENDED_PREVIEW04_RUNNING",pid=proc.pid,profile=str(P),smoke=a.owner_smoke)),flush=True);ec=proc.wait();after=retained(C)
  if a.owner_smoke:
   out=dict(status="ACTUAL_ATTENDED_PREVIEW04_RUNTIME_TERMINAL_PENDING_CONTROL_REVIEW",source=o["source"],dll_sha256=o["dll_sha256"],copy_sha256=o["copy_sha256"],profile=str(P),actual_game_exit=ec,actual_log=str(log),actual_log_sha256=sha(log),retention_before=before,retention_after=after,ordinary_save_mutation=before!=after,release_eligible=False)
   with receipt.open("xb")as f:f.write(canon(out));print(receipt,sha(receipt))
  req(ec==0 and before==after,"Actual attended terminal, old saves/owners unchanged")
if __name__=="__main__":main()
