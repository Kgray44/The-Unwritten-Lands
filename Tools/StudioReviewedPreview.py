"""Private V2 launcher/admission: no actions on import. No V1 pointer changes.
Only the exact MossColonies owner adapter is implemented. Copy and asset seals
must be produced by the isolated copy owner before calling this module.
"""
from pathlib import Path,PurePosixPath
import hashlib,json,re,struct,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/"Tests/WildwoodStudio"))
from StudioLocalPreview import require,sha,seed_settings,inspect_runtime

SUPPORTED_MASK=4
PROFILE="STUDIO_LOCAL_PLAYABLE_V2_MOSS"
REGIONS=("Forest","Bank","Raised","Slope","Offtrail","ForestReturn","Shore","PondOutlet")
ROOT=Path(r"D:\UnwrittenLands")

def hexstr(v,n):return isinstance(v,str) and re.fullmatch(r"[0-9a-f]{"+str(n)+r"}",v) is not None and int(v,16)!=0

def regular(root,p):
    root=Path(root);p=Path(p)
    require(p.is_file() and not p.is_symlink() and p.resolve()==p and p.is_relative_to(root),"missing/redirected/private path: "+str(p))
    return p

def pinned(root,p,pin):
    require(hexstr(pin,64),"exact SHA256 required")
    f=regular(root,p);require(sha(f)==pin,"immutable evidence changed: "+str(f));return f

def read(p):return json.loads(Path(p).read_text(encoding="utf-8-sig"))

def native_assets(project,seal_path,pin):
    """Seal covers every actual Content package and binary sidecar, no extras."""
    q=read(pinned(project.parent,seal_path,pin))
    require(q.get("project")==str(project) and isinstance(q.get("files"),list),"wrong asset seal project")
    rows=q["files"];require(rows and len(rows)<=5000,"bounded actual asset manifest required")
    seen=set();ext={".uasset",".uexp",".ubulk",".uptnl",".umap"}
    for x in rows:
        rel=PurePosixPath(x["path"])
        require(rel.parts[0]=="Content" and ".." not in rel.parts and rel.suffix in ext and str(rel)==x["path"] and str(rel) not in seen,"invalid/duplicate content seal")
        f=pinned(project,project.joinpath(*rel.parts),x["sha256"])
        require(f.stat().st_size==x["bytes"],"actual asset length changed")
        seen.add(str(rel))
    actual={f.relative_to(project).as_posix() for f in (project/"Content").rglob("*") if f.is_file() and f.suffix.lower() in ext}
    require(actual==seen,"actual complete asset package closure differs from reviewed seal")
    return pin

RELOCATED_MODULES={"Binaries/Win64/UnrealEditor-UnwrittenLands.dll","Binaries/Win64/UnrealEditor-CanopyReview.dll",
                   "Binaries/Win64/UnrealEditor.modules","Binaries/Win64/UnrealEditor.uclasses","Binaries/Win64/UnwrittenLandsEditor.target"}

def verify_relocated_compile(source,project,cp,c,copy_sha,assets,compile_log):
    """A real prior compile in another exact copy, not a second compile pass.
    The serialized copy writer attests origin before/after, and this official
    launcher rechecks the immutable archived origin receipt and destination
    bytes. Origin may subsequently evolve without mutating this independent
    qualified copy; previous receipt/log/image files remain pinned.
    """
    require(c.get("local_compile_performed") is False and c.get("origin_source_verified_before_after") is True and c.get("package_built") is False,"explicit relocation scope required")
    origin=Path(c["origin_project"])
    require(origin!=project and origin.parent.parent==ROOT/"WildwoodStudioRuntime" and origin.name=="Project","separate ordinary experimental origin required")
    old=read(pinned(project.parent,c["archived_origin_copy_receipt"],c["origin_copy_receipt_sha256"]))
    require(old["source"]==source and old["project"]==str(origin) and old["source_tree_sha256"]==cp["source_tree_sha256"] and old["source_include_closure"]==cp["source_include_closure"] and old["project_sha256"]==cp["project_sha256"] and old["private_renderer_sha256"]==cp["private_renderer_sha256"],"origin and relocated source, descriptor, renderer or support identity diverged")
    prior=read(pinned(ROOT/"Evidence",c["origin_compile_receipt"],c["origin_compile_receipt_sha256"]))
    require(prior.get("status")=="ACTUAL_EDITOR_COMPILE_ONLY_PASS" and prior.get("source")==source and prior.get("project")==str(origin) and prior.get("copy_receipt_sha256")==c["origin_copy_receipt_sha256"] and prior.get("editor_exit")==0 and prior.get("editor_dll_sha256")==c["editor_dll_sha256"] and prior.get("publication_authority") is False,"exact actual original compilation missing")
    require(c["editor_log_sha256"]==prior["editor_log_sha256"],"actual compile log seal differs")
    pinned(ROOT/"Evidence",compile_log,prior["editor_log_sha256"])
    m=read(pinned(project.parent,c["relocation_manifest"],c["relocation_manifest_sha256"]))
    require(m.get("source")==source and m.get("origin_project")==str(origin) and m.get("project")==str(project) and m.get("origin_copy_sha256")==c["origin_copy_receipt_sha256"] and m.get("origin_compile_sha256")==c["origin_compile_receipt_sha256"] and m.get("source_tree_sha256")==cp["source_tree_sha256"] and m.get("asset_seal_sha256")==assets and m.get("source_verified_before_after") is True and m.get("original_assets_identical_to_relocated") is True,"exact relocated binary/content source seal absent")
    require(cp.get("v2_relocation",{}).get("manifest_sha256")==c["relocation_manifest_sha256"],"copy receipt not bound to relocation proof")
    files=m["runtime_files"];seen=set()
    for row in files:
        rel=PurePosixPath(row["path"])
        require(rel.parts and ".." not in rel.parts and not rel.is_absolute() and str(rel)==row["path"] and str(rel) not in seen,"unsafe duplicate relocated native row")
        require(str(rel) in RELOCATED_MODULES or str(rel) in {"UnwrittenLands.uproject","Intermediate/GenesisBuild.h"} or rel.parts[0] in {"Source","Tests","Config","Shaders"},"unexpected relocated native path")
        f=pinned(project,project.joinpath(*rel.parts),row["sha256"])
        require(f.stat().st_size==row["bytes"],"relocated native file length changed")
        seen.add(str(rel))
    require(RELOCATED_MODULES<=seen and {"UnwrittenLands.uproject","Config/DefaultEngine.ini","Intermediate/GenesisBuild.h"}<=seen and any(x.startswith("Source/") for x in seen) and any(x.startswith("Tests/") for x in seen),"incomplete exact relocated module/source closure")
    actual={f.relative_to(project).as_posix() for folder in ("Source","Tests","Config","Shaders","Binaries/Win64") for f in (project/folder).rglob("*") if f.is_file()}
    require(actual==seen-{"UnwrittenLands.uproject","Intermediate/GenesisBuild.h"},"unexpected relocated source/module bytes")
    require('Revision=TEXT("'+source+'")' in (project/"Intermediate/GenesisBuild.h").read_text(encoding="utf8"),"full40 native revision stamp missing")
    modules=read(project/"Binaries/Win64/UnrealEditor.modules")
    require(modules.get("Modules")=={"CanopyReview":"UnrealEditor-CanopyReview.dll","UnwrittenLands":"UnrealEditor-UnwrittenLands.dll"} and modules.get("BuildId"),"relocated editor module roster mismatch")
    require(next(x["sha256"] for x in files if x["path"]=="Binaries/Win64/UnrealEditor-UnwrittenLands.dll")==prior["editor_dll_sha256"],"exact actual main DLL mismatch")
    require(c.get("editor_exit") is None,"relocation is not an independent successful compilation")

def exact_candidate(source,project,copy_receipt,copy_sha,asset_seal,asset_sha,compiled,compiled_sha,compile_log):
    require(hexstr(source,40),"exact source revision required")
    project=Path(project)
    require(project.resolve()==project and project==ROOT/"WildwoodStudioV2Runtime"/source[:12]/"Project","dedicated new V2 copy only")
    require(regular(project,project/"UnwrittenLands.uproject"),"actual distinct project required")
    cp=read(pinned(project.parent,copy_receipt,copy_sha))
    require(cp.get("source")==source and cp.get("project")==str(project) and cp.get("package_built") is False,"exact isolated copy receipt")
    pinned(project,project/"UnwrittenLands.uproject",cp["project_sha256"])
    pinned(project,project/"Config/DefaultEngine.ini",cp["private_renderer_sha256"])
    assets=native_assets(project,asset_seal,asset_sha)
    c=read(pinned(ROOT/"Evidence",compiled,compiled_sha))
    require(c.get("source")==source and c.get("project")==str(project) and c.get("publication_authority") is False and c.get("copy_receipt_sha256")==copy_sha,"exact candidate compile identity")
    if c.get("status")=="ACTUAL_EDITOR_COMPILE_ONLY_PASS":
        require(c.get("editor_exit")==0,"actual candidate compilation failed")
        pinned(ROOT/"Evidence",compile_log,c["editor_log_sha256"])
    elif c.get("status")=="ACTUAL_EDITOR_COMPILE_REUSED_EXACT_RELOCATED_DLL":
        verify_relocated_compile(source,project,cp,c,copy_sha,assets,compile_log)
    else:
        raise RuntimeError("actual compile or explicit exact relocated native receipt required")
    dll=pinned(project,project/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll",c["editor_dll_sha256"])
    return {"compile_mode":c["status"],"origin_compile_sha256":c.get("origin_compile_receipt_sha256"),"source":source,"dll":c["editor_dll_sha256"],"dll_sha1":hashlib.file_digest(dll.open("rb"),"sha1").hexdigest(),"copy":copy_sha,"assets":assets,"project":str(project),"compiled":compiled_sha,"mask":SUPPORTED_MASK}

def validate_images(receipt,profile):
    images=receipt.get("images");require(isinstance(images,dict) and len(images)>0,"real native image evidence missing")
    for name,x in images.items():
        f=pinned(profile/"Saved/Screenshots",x["file"],x["sha256"])
        with f.open("rb") as stream:h=stream.read(24)
        require(h[:8]==b"\x89PNG\r\n\x1a\n" and h[12:16]==b"IHDR" and struct.unpack(">II",h[16:24])==(x["width"],x["height"]),"actual raster identity mismatch: "+name)
    return images

def same_fixture(candidate,p,ppin,log):
    q=read(pinned(ROOT/"Evidence",p,ppin));profile=Path(q["profile"])
    require(profile.parent==ROOT/"Tests" and profile.name.startswith("WayfinderTest-Studio-V2-") and profile.resolve()==profile,"separate V2 fixture evidence")
    for k,v in (("source",candidate["source"]),("project",candidate["project"]),("editor_dll_sha256",candidate["dll"]),("copy_receipt_sha256",candidate["copy"]),("reviewed_v2_mask",SUPPORTED_MASK),("game_exit",0),("publication_authority",False),("saved_journey_authority",False),("package_built",False)):
        require(q.get(k)==v,"actual same-candidate fixture mismatch: "+k)
    if candidate["compile_mode"]=="ACTUAL_EDITOR_COMPILE_REUSED_EXACT_RELOCATED_DLL":
        require(q.get("editor_exit") is None and q.get("origin_editor_exit")==0 and q.get("local_compile_performed") is False and q.get("origin_compile_receipt_sha256")==candidate["origin_compile_sha256"],"relocated fixture must not claim independent compile")
    else:require(q.get("editor_exit")==0,"actual same-project compile missing")
    require(q.get("reviewed_v2_asset_seal_sha256")==candidate["assets"],"exact candidate assets mismatch")
    data=pinned(ROOT/"Evidence",log,q["actual_log_sha256"]).read_text(errors="replace")
    require("STUDIO_LOCAL_PREVIEW policy=V2 cc0=1 ground_art=0 typed_mask=4 private_journey=1" in data and "STUDIO_LOCAL_PREVIEW policy=V1" not in data and "STUDIO_GROUND_ART_TRIAL admitted=" not in data,"actual exact typed route logs required")
    validate_images(q,profile)
    return q,data

def verify_owner(candidate,route,route_sha,route_log,geography,geo_sha,geo_log,approval,approval_sha):
    from MossColonyEvidence import inspect as moss_inspect
    r,rl=same_fixture(candidate,route,route_sha,route_log)
    g,gl=same_fixture(candidate,geography,geo_sha,geo_log)
    require(Path(r["profile"]).name.startswith("WayfinderTest-Studio-V2-Menu-") and Path(g["profile"]).name.startswith("WayfinderTest-Studio-V2-Coverage-") and r["profile"]!=g["profile"] and r["status"]=="LOCAL_EDITOR_ROUTE_PASS_PENDING_VISUAL_REVIEW" and g["status"]=="LOCAL_EDITOR_COVERAGE_PASS_PENDING_VISUAL_REVIEW","two distinct actual scoped routes")
    require("STUDIO_REVIEW_LOCAL PASS menu_travel=1 real_walk=1 no_saves=1 return=1 reentry=1" in rl,"actual return/no-save/reentry not observed")
    require(tuple(g["actual_seated_geographic_regions"])==REGIONS and tuple(x["scene"] for x in g["actual_seat_coordinates"])==REGIONS,"actual eight geographic seats missing")
    seats=re.findall(r"STUDIO_(?:COVERAGE|HYDRAULIC)_SEAT_RESIDENCY scene=(\S+) nominal_m=([-\d.]+),([-\d.]+) actual_seat_m=([-\d.]+),([-\d.]+)",gl)
    require(tuple(x[0] for x in seats)==REGIONS,"actual native geographic seat log count/order")
    for row,actual in zip(g["actual_seat_coordinates"],seats):
        require(row["nominal_m"]==row["actual_m"] and row["actual_m"]==[float(actual[3]),float(actual[4])] and [float(actual[1]),float(actual[2])]==row["nominal_m"],"actual seat moved or receipt mismatch")
    require("STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6" in gl,"actual settled full coverage terminal required")
    rs=r["local_preview_runtime"]["actual_selected_scene_stages"];gs=g["local_preview_runtime"]["actual_selected_scene_stages"]
    require(tuple(rs)==("ArrivalSettled","ReentrySettled") and tuple(gs)==tuple("Coverage"+x for x in REGIONS[:6]),"actual renderer stage scope")
    # Existing V1 renderer/CC0/material/texture readbacks are still mandatory;
    # policy identity differs only in the exact typed V2 prefix.
    inspect_runtime(rl,rs,2,policy="V2")
    inspect_runtime(gl,gs,1,policy="V2")
    route_feature=moss_inspect(rl)
    require(route_feature["actual_unique_instances"]>0,"actual menu route moss proof absent")
    feature=moss_inspect(gl)
    require(feature["actual_unique_instances"]>0 and feature["release_eligible"] is False,"native bounded moss proof missing")
    reviewed_images={x:row["sha256"] for proof in (r,g) for x,row in proof["images"].items()}
    require(len(reviewed_images)==len(r["images"])+len(g["images"]),"duplicate actual image labels")
    a=read(pinned(ROOT/"Evidence",approval,approval_sha))
    require(a=={"status":"REVIEWED_V2_OWNER_VISUAL_ACCEPTED","identity":candidate,"route_sha256":route_sha,"geography_sha256":geo_sha,"feature_sha256":sha(Path(geo_log)),"scope":"MOSS_COLONIES_ONLY","publication_authority":False,"owner_visual_accepted":True,"reviewed_images":reviewed_images},"exact reviewed visual approval/evidence required; no default")
    return route_sha,geo_sha,approval_sha+":"+sha(Path(geo_log))

def manifest(candidate,kind,proof=None):
    require(candidate["mask"]==SUPPORTED_MASK and kind in ("fixture","owner"),"unsupported V2 mask")
    require((kind=="owner")==bool(proof),"owner requires actual reviewed feature proof")
    require(all(hexstr(candidate[k],n) for k,n in (("source",40),("dll",64),("dll_sha1",40),("copy",64),("assets",64))),"invalid exact candidate identity")
    if proof:
        require(len(proof)==3 and hexstr(proof[0],64) and hexstr(proof[1],64) and len(proof[2].split(":"))==2 and all(hexstr(v,64) for v in proof[2].split(":")) and len({proof[0],proof[1],*proof[2].split(":")})==4,"distinct exact owner and feature proof hashes")
    return "\n".join(("STUDIO_REVIEWED_PREVIEW_V2",kind,candidate["source"],candidate["dll"],candidate["dll_sha1"],candidate["copy"],candidate["assets"],str(SUPPORTED_MASK),*(proof or ("-","-","-")))).encode("ascii")

def seal_manifest(candidate,kind,proof=None):
    p=Path(candidate["project"])/"StudioReviewedPreviewV2"/(kind+".manifest")
    require(p.resolve()==p,"redirected manifest")
    b=manifest(candidate,kind,proof)
    p.parent.mkdir(exist_ok=True)
    with p.open("xb") as f:f.write(b)
    return {"path":str(p),"sha256":hashlib.sha256(b).hexdigest(),"sha1":hashlib.sha1(b).hexdigest()}

def launch_arguments(candidate,kind,manifest_receipt,profile,editor,log,proof=None,coverage=False):
    # Caller must re-run exact_candidate and verify_owner for owner; never
    # bypass the approved manifest or accept an arbitrary profile/flag set.
    p=Path(candidate["project"]);m=p/"StudioReviewedPreviewV2"/(kind+".manifest")
    f=pinned(p,m,manifest_receipt["sha256"])
    require(f.read_bytes()==manifest(candidate,kind,proof) and hashlib.sha1(f.read_bytes()).hexdigest()==manifest_receipt["sha1"],"manifest not exact reviewed bytes")
    prof=Path(profile)
    require(prof.resolve()==prof and ((kind=="owner" and prof==ROOT/"StudioPlayerProfileV2" and not coverage) or (kind=="fixture" and prof.parent==ROOT/"Tests" and prof.name.startswith("WayfinderTest-Studio-V2-") and not prof.exists())),"exact isolated profile")
    require(Path(log).parent==ROOT/"Evidence" and not Path(log).exists(),"fresh log required")
    args=[str(editor),str(p/"UnwrittenLands.uproject"),"/Game/UnwrittenLands/Worlds/Maps/L_Windward?game=/Script/UnwrittenLands.HorizonMode"+("?WildwoodStudio01" if coverage else ""),"-game","-WildwoodStudioProject","-StudioLocalPreviewV2","-SaveToUserDir","-NoLiveCoding","-NoAutoRecompile","-NoP4","-NoRestoreOpenAssets","-NoSplash","-Windowed","-ForceRes",("-ResX=1280" if kind=="fixture" else "-ResX=2560"),("-ResY=720" if kind=="fixture" else "-ResY=1600"),f"-UserDir={prof}",f"-AbsLog={log}",f"-StudioV2ManifestSHA1={manifest_receipt['sha1']}"]
    if kind=="fixture":
        args+=["-Unattended","-RenderOffscreen","-AudioRenderOffscreen","-WaymarkTest","-NoSound","-WildwoodStudioCoverage" if coverage else "-WildwoodStudioReview",
               "-WayfinderReview","-StudioSeatWitness","-StudioGroundFootprintWitness","-StudioGroundLifeWitness","-StudioLightingReadback"]
        args+=(["-StudioHydraulicWitness","-StudioHydraulicCloseWitness"] if coverage else ["-WildwoodStudioCurtainReview"])
    return args

def cli():
    import argparse,sys
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--config",required=True);ap.add_argument("--config-sha",required=True)
    ap.add_argument("--action",required=True,choices=("prepare-fixture","prepare-owner","owner-command","fixture-command"))
    ap.add_argument("--attempt",required=True);ap.add_argument("--coverage",action="store_true")
    a=ap.parse_args()
    require(re.fullmatch(r"[a-z0-9-]{1,32}",a.attempt) is not None,"fresh bounded attempt")
    conf=read(pinned(ROOT/"Evidence",a.config,a.config_sha));c=conf["candidate"]
    candidate=exact_candidate(**c)
    owner=a.action in ("prepare-owner","owner-command")
    proof=verify_owner(candidate,**conf["actual_owner_evidence"]) if owner else None
    kind="owner" if owner else "fixture"
    if a.action.startswith("prepare-"):
        require(not a.coverage,"manifest preparation does not run a route")
        print(json.dumps(seal_manifest(candidate,kind,proof)));return
    m=conf[kind+"_manifest"]
    prof=ROOT/"StudioPlayerProfileV2" if owner else ROOT/"Tests"/("WayfinderTest-Studio-V2-"+("Coverage-" if a.coverage else "Menu-")+a.attempt)
    editor=Path.home()/"Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor.exe"
    require(editor.is_file() and editor.resolve()==editor,"installed exact engine")
    log=ROOT/"Evidence"/("studio-reviewed-v2-"+a.attempt+("-coverage" if a.coverage else "-route")+"-Game.log")
    args=launch_arguments(candidate,kind,m,prof,editor,log,proof,a.coverage)
    if owner:
        # Called under the existing worker+registry admission from PlayStudioV2.
        # Preserve existing user preferences; seed only an absent config.
        for folder in ("Windows","WindowsEditor"):
            file=prof/"Saved/Config"/folder/"GameUserSettings.ini"
            cursor=file
            while cursor.is_relative_to(prof):
                require(cursor.resolve()==cursor,"redirected V2 profile")
                if cursor==prof:break
                cursor=cursor.parent
            if not file.exists():seed_settings(prof,folder,2560,1600)
    print(json.dumps({"args":args,"project":candidate["project"],"profile":str(prof),"mask":candidate["mask"],"candidate":candidate,"manifest":m}))
if __name__=="__main__":cli()
