"""Owner05 isolated feedback launcher. No fixture, automated controls, or activation absent exact review."""
from pathlib import Path
import argparse,hashlib,json,os,re,subprocess,sys
R=Path(r"D:\UnwrittenLands");E=R/"Evidence";P=R/"StudioHanamiResearchProfiles/Hanami-PrivatePreview05-Owner"
MAP="d666201e191743fa06ab6e4a7f1513b1e57e723a07f277eb78cab34b104db417"
RECIPE_FEATURES={"actual_crown_fall","actual_freshwater_scattering","actual_open_area","actual_low_forest_apron","actual_known_wood_camera","actual_leaf_color"}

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
  p.parent.mkdir(parents=True,exist_ok=True)
  with p.open("xb")as f:f.write(b)
def retained(C):
 names=("latest.json","lantern-preview.json","Play.cmd","Play.ps1","PlayHanamiResearchPreview.cmd","PlayHanamiResearchPreview03.cmd","PlayHanamiResearchPreview04.cmd","HanamiPrivatePreview04Runtime/1d70a03e4e1e/studio-copy.json","HanamiPrivatePreview04Runtime/1d70a03e4e1e/Project/Binaries/Win64/UnrealEditor-UnwrittenLands.dll","PlayLanternPreview.cmd","PlayLanternPreview.ps1","PlayWildwoodStudioPreview.cmd","WildwoodStudioRuntime/4c4c6c07dada/studio-copy.json","WildwoodStudioRuntime/4c4c6c07dada/Project/Binaries/Win64/UnrealEditor-UnwrittenLands.dll","WildwoodStudioRuntime/a724ed927c96/studio-copy.json","WildwoodStudioRuntime/a724ed927c96/Project/Binaries/Win64/UnrealEditor-UnwrittenLands.dll")
 d={str(R/n):sha(R/n) for n in names}
 for q in (C/"studio-copy.json",C/"Project/Binaries/Win64/UnrealEditor-UnwrittenLands.dll"):d[str(q)]=sha(q)
 for loc in (R/"StudioPlayerProfile",R/"StudioPlayerProfileV2",R/"StudioHanamiResearchProfiles/Hanami-PrivatePreview02-Owner",R/"StudioHanamiResearchProfiles/Hanami-PrivatePreview03-Owner",R/"StudioHanamiResearchProfiles/Hanami-PrivatePreview04-Owner",P):
  for q in(loc/"Saved/SaveGames").rglob("*"):
   if q.is_file():d[str(q)]=sha(q)
 return d
def inspect(a):
 req(a.approval.is_relative_to(E) and a.approval.resolve()==a.approval,"Exact private root review")
 o=j(pin(a.approval,a.approval_sha));req(o["status"]=="ROOT_REVIEWED_HANAMI_PREVIEW05_OWNER_BUILD" and o["scope"]=="PRIVATE_FEEDBACK_ONLY" and o["mask"]==2447 and o["no_save"] and o["live_climate"] and o["calibrated_live"] and o["tall_grass"] and o["carpet"] and o["detached_air"] and not o["old_atlas"] and o["natural_inlet"] and o["meadow_relief"] and o["rock_moss"] and all(o[k] for k in ("natural_landforms","crown_fall","freshwater_scattering","leaf_color","pn_infill","open_area","canopy_passage","dielectric_water")) and not o["release_eligible"] and not o["publication_authority"],"Exact fixed feedback recipe")
 src=o["source"];req(re.fullmatch("[a-f0-9]{40}",src),"Final exact native revision")
 C=R/"HanamiPrivatePreview05Runtime"/src[:12];W=C/"Project"
 c=j(pin(C/"studio-copy.json",o["copy_sha256"]));req(c["source"]==src and c["project"]==str(W) and not c.get("package_built",False),"Exact frozen distinct runtime")
 dll=pin(W/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll",o["dll_sha256"])
 pin(W/"UnwrittenLands.uproject",c["project_sha256"]);pin(W/"Config/DefaultEngine.ini",c["private_renderer_sha256"])
 header=pin(W/"Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview05OwnerPrivate.h",o["private_header_sha256"])
 decision=evidence(o["research_decision"]);d=j(decision);dh=sha(decision,"sha1")
 req(('TEXT("'+dh+'")').encode() in header.read_bytes(),"Exact compiled owner05 decision")
 req(d["status"]=="ROOT_REVIEWED_HANAMI_PREVIEW05_ART_FEEDBACK" and d["feedback_access_reviewed"] and re.fullmatch("[a-f0-9]{8}",d["geometry_digest"]) and int(d["geometry_digest"],16)!=0 and d["water_source_sha1"].lower()=="8046efc16f3318839311557750bf0bf2f3032dd5" and d["mask"]==2447 and d["actual_required_features"] and d["bracken_d"]==o["bracken_d"] and not d["release_eligible"] and not d["publication_authority"] and not d["final_visual_accepted"] and not d["final_frame_pacing_accepted"],"Actual reviewed art feedback only")
 fixture=j(pin(Path(d["fixture_path"]),d["fixture_sha256"]));req(fixture["source"]==d["fixture_source"] and fixture["status"]=="ACTUAL_COHESIVE_ART_RENDER_TECHNICAL_PASS_VISUAL_REVIEW_REQUIRED" and fixture["actual_game_exit"]==0 and fixture["retention_before"]==fixture["retention_after"] and not fixture["release_eligible"],"Actual exact independent art terminal")
 pin(Path(fixture["actual_log"]),fixture["actual_log_sha256"]);pin(Path(d["review_path"]),d["actual_visual_review_sha256"]);pin(Path(d["compass_path"]),d["actual_compass_review_sha256"])
 req(RECIPE_FEATURES<=set(d["actual_required_features"]) and set(d["actual_required_features"])<=set(fixture["actual"]["independent_feature_evidence"]) and not set(d["actual_required_features"])&set(fixture["actual"]["independent_feature_holds"]),"Actual reviewed physical and source gates")
 inv={p.relative_to(W).as_posix():p.stat().st_size for p in(W/"Content").rglob("*")if p.is_file()}
 req(len(inv)==o["content_count"]==1699 and hashlib.sha256(canon(inv)).hexdigest()==o["content_map"]==MAP,"Exact content inventory map")
 for phase,status in (("compile","ACTUAL_EDITOR_COMPILE_ONLY_PASS"),("route","LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW")):
  row=o["normal_receipts"][phase];v=j(evidence(row));req(v["source"]==src and v["status"]==status and v["editor_exit"]==0 and v["editor_dll_sha256"]==o["dll_sha256"] and v["copy_receipt_sha256"]==o["copy_sha256"] and (phase=="compile" or v["game_exit"]==0),"Exact current ordinary "+phase);evidence(dict(path=row["raw_path"],sha256=row["raw_sha256"]))
 required_receipts={"StudioYoshinoReceipt.json":"c0b8e2840dfc1ca6ef68d7a309872c3f7d3c35a69c2d8b23ba4583e402e12318","StudioHanamiPetalReceipt.json":"c3d9f9c8409a166a1df55a5262075ebd7eceac499c513abe8a00318a6ce47588","StudioVendorGrassTallTrialReceipt.json":"8d90e6e2542c6cc8bb766bf3b348857179d77ccf78e3558bfa8f9fbf1542a34a","StudioHanamiThe8FloorReceipt.json":"de3e96adef25dfcbe9c024ccfcce27037fd9c2ce2b5f49a4a381c0410b040c58","StudioHanamiArtForestFloorReceipt.json":"acf640cc5d67804fd548693eeb4ea38bf30751bdcfdf3904587dc9cff7dea11f","SM_gravel_001-columns.tsv":"a04a6bd7152d8f67a08a3acb267188f686f5e0e5046b8c8b539a5d90328e80ca","SM_gravel_002-columns.tsv":"a1ff489e3d89d4cee22109c1183debe6844b76fed0dd17332726569a167bacb8","SM_gravel_003-columns.tsv":"55a38013244db4d71b77f08b4e454c05b09c0e4c752d405c69f454472669d996","StudioRiverRockDryApproval.tsv":"dc8b7b90ecaef6c4abbe19fd86c0d5818439e7668fa81f40693a7e263664c1a8","StudioRiverRockOpenNativeOptical.json":"3aafa9485a4dbbd9b9c1a651f7151854e08259dcea0a8814889ed6fe36bb9071","Saved/StudioHanamiWholeFloorHeight16.raw":"07a698c14273f34072f59e87418621796de55da7a17d0ca270dd2cc8a1aa200d"}
 required_receipts.update({"StudioHanamiPetalDepositReceipt.json":"aa2faa9170374faff6b2adcbb0da19b910352e3e3f11060c8bae024430e1a5ca","StudioHanamiLeafColorTransferReceipt.json":"1542a1c8f0f4f310acc50c99bf372b688f69ba85333c37276f329d5f587ad8de","StudioHanamiWaterDielectricAdditiveTransfer.json":"f2f5d2bb687fc4bb8acbb6c7a03aaa870da977b9fc97e86d1c4f91182709b13b","StudioHanamiWaterDielectricAuthorFresh.json":"ad72e694e852cc5ed5ee5b18f083b2f7e7a19482a1a41778ce63a3a1b1b77309","StudioPNConnectedBladeTrialReceipt.json":"0304f234ab890e7b7190c477e1f95dc6e610f6a0691872378615600bb8e925b2"})
 if d["bracken_d"]:required_receipts["StudioBrackenNearReceipt.json"]="5a3033b5d319f2289379f491d2aa3c2010953fd13f0f85bd03f94e5ba8ca85dc"
 rows=o["private_profile_receipts"];req(len(rows)==len(required_receipts) and {r["name"]:r["sha256"]for r in rows}==required_receipts,"Exact authentic art private receipts and physical height sidecar; no atlas")
 for row in rows:evidence(row)
 pin(W/"Content/Foundry/StudioTerrain/HanamiArtForestFloor/M_HanamiArtForestFloor.uasset","7c9512c74f70de2c8951fc3382c9d35623e49680f6f9223becec021878b95f38")
 pin(W/"Content/Foundry/StudioTerrain/HanamiGroundAntiRepeat3m/M_HanamiGroundAntiRepeat3m.uasset","41596c4e9f480bef69109fa4e215994f3c6ceb19b193468bb3dfff6754c01ee6")
 pin(W/"Content/Foundry/StudioTerrain/HanamiRockMossFinish/M_HanamiRockMossFinish.uasset","450c2503b0c2ba5055c6943dd0c617c48d68b8f930310ec87cb5425c49bbdd93")
 for name,h in (("Content/Foundry/StudioTerrain/HanamiPetalDeposit/M_HanamiPetalDeposit.uasset","76792b598ec2487eb80800bab590ee52682a0f1e9f7f357ec318d984b9164c1c"),("Content/Foundry/StudioTerrain/HanamiArtLeafColorTransfer/M_HanamiPetalDepositLeafColorTransfer.uasset","d96c0c58a341c7d9c74e156b19f92760953527f8410256413deb23d8406f22fb"),("Content/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterDielectric.uasset","e8e6f4be6acd9ceefc288d811ab8d779b73d720227dce3af10552f73f324383b")):pin(W/name,h)
 if a.launch:
  sm=j(evidence(o["attended_smoke"]));req(sm["source"]==src and sm["dll_sha256"]==o["dll_sha256"] and sm["copy_sha256"]==o["copy_sha256"] and sm["actual_user_control"] and sm["actual_return_reentry"] and sm["actual_no_ordinary_save_mutation"] and sm["actual_game_exit"]==0 and sm["feedback_playable_reviewed"] and sm["actual_live_light_restore"] and sm["actual_terrain_digest"]==d["geometry_digest"] and sm["actual_grass_native_roots"]>0 and sm["actual_crown_fall_positive"]>0 and sm["actual_compass_routes"] and sm["actual_variometer_audio"] and not sm["final_visual_accepted"] and not sm["final_frame_pacing_accepted"],"Exact same-build real two-entry attended feedback smoke")
 manifest="\n".join(("HANAMI_PRIVATE_PREVIEW05_REVIEWED_OWNER",src,sha(dll,"sha1"),o["copy_sha256"],MAP,"2447",dh,o["research_decision"]["sha256"],sha(C/"studio-copy.json","sha1"))).encode()
 req(manifest.count(b"\n")==8 and not manifest.endswith(b"\n"),"Exact native manifest")
 return o,C,W,decision,manifest
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument("--approval",type=Path,required=True);p.add_argument("--approval-sha",required=True);g=p.add_mutually_exclusive_group(required=True);g.add_argument("--inspect",action="store_true");g.add_argument("--owner-smoke",action="store_true");g.add_argument("--launch",action="store_true");p.add_argument("--smoke-attempt");a=p.parse_args()
 req((a.owner_smoke and a.smoke_attempt and re.fullmatch("[a-z0-9-]{1,24}",a.smoke_attempt)) or (not a.owner_smoke and not a.smoke_attempt),"Fresh explicit smoke label")
 o,C,W,decision,manifest=inspect(a)
 if a.inspect:print(json.dumps(dict(status="EXACT_REVIEWED_PREVIEW05_OWNER_READ_ONLY_READY",source=o["source"],profile=str(P),native=False,release=False)));return
 sys.dont_write_bytecode=True;sys.path.insert(0,str(Path(__file__).resolve().parents[1]));os.environ["UNWRITTEN_D_BUILD"]="1"
 import DStorageProfile as Storage,Package as Worker,StudioNative as Native
 req(Worker.D_ONLY and Worker.ROOT==R,"D-only worker")
 def idle():req(not Worker.playing() and not Native.foreign_native() and not Worker.ACTIVE.exists() and not Worker.PENDING.exists() and not(R/"gaming-mode.gate").exists(),"Owner/native/gaming active")
 with Worker.lock("worker"):
  idle();Worker.preflight();req(inspect(a)==(o,C,W,decision,manifest),"Exact under-lock review");before=retained(C)
  P.mkdir(parents=True,exist_ok=True);req(P.resolve()==P and not P.is_symlink(),"Distinct private profile")
  for row in o["private_profile_receipts"]:immutable(P/row["name"],evidence(row).read_bytes())
  immutable(P/"HanamiPreview05-reviewed-research.json",decision.read_bytes());immutable(P/"HanamiPreview05.manifest",manifest)
  flags=["-game","-StudioHanamiPreview05","-WildwoodStudioProject","-SaveToUserDir","-StudioCC0Production","-WildwoodStudioGroundTrial","-StudioSeatWitness","-StudioBiomePopulationTrial",f"-UserDir={P}",f"-StudioHanamiPreview05ManifestSHA1={sha(P/'HanamiPreview05.manifest','sha1')}","-Windowed","-NoSplash"]
  if a.owner_smoke:
   logs=P/"Saved/Logs";logs.mkdir(parents=True,exist_ok=True);log=logs/("HanamiPreview05Smoke-"+a.smoke_attempt+".log");receipt=E/f"hanami-preview05-{o['source'][:8]}-{a.smoke_attempt}-actual-runtime.json";req(not log.exists() and not receipt.exists(),"Fresh smoke");flags.extend(("-StudioHanamiPreview05Smoke",f"-ABSLOG={log}"))
  editor=Path.home()/"Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe";req(editor.is_file(),"Installed UE5.9")
  env={**os.environ,**Storage.environment()};idle();proc=subprocess.Popen([str(editor),str(W/"UnwrittenLands.uproject"),"/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode",*flags],cwd=W,env=env)
  print(json.dumps(dict(status="ATTENDED_PREVIEW05_RUNNING",pid=proc.pid,profile=str(P),smoke=a.owner_smoke)),flush=True);ec=proc.wait();after=retained(C)
  if a.owner_smoke:
   out=dict(status="ACTUAL_ATTENDED_PREVIEW05_RUNTIME_TERMINAL_PENDING_CONTROL_REVIEW",source=o["source"],dll_sha256=o["dll_sha256"],copy_sha256=o["copy_sha256"],profile=str(P),actual_game_exit=ec,actual_log=str(log),actual_log_sha256=sha(log),retention_before=before,retention_after=after,ordinary_save_mutation=before!=after,release_eligible=False)
   with receipt.open("xb")as f:f.write(canon(out));print(receipt,sha(receipt))
  req(ec==0 and before==after,"Actual attended terminal, old saves/owners unchanged")
if __name__=="__main__":main()
