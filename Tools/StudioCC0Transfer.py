"""Admit only exact *fresh native verified* CC0 packages into the private
Studio copy. Separate additive receipt; no native, no runtime registration,
no ordinary project or package pointers, no source/renderer change.
"""
from __future__ import annotations
import argparse,json,os,re,shutil
from pathlib import Path,PurePosixPath
import StudioProject as S
from StudioNative import foreign_native
ORIGIN="5289585ea13dda83181c92876362dd8b35e5a473"
MANIFEST="f3d03235c588487f194292dfaf79a89472fb15e7efa2fc88a19701770a6a7a50"
AUTHOR_SOURCE="8fe47887e2ab2814d987b0323fcd6e16bc60e33f"
HELD_AUTHOR="9119df9e31151a5c8de69a0ac5450ca857400e9c8f056e9cc862bb37a46b9f14"
HELD_AUTHOR_LOG="9af11e6c9da40730d9044946984c8827446bb23e481259e45395c0c87ad847ce"
HELD_AUTHOR_RECEIPT="ec2ce7d515ee1f3bfbaeaea2ef56df1cc8e32538b5e13a505c87f7ccddc14ff1"
FRESH_RESULT="621791662ac9a977a9e17da0acc360dd6b073dd17e8a037cc948850de8abaf55"
FRESH_LOG="304455733a77579d0275f89a8f0822a4e3848a53061141ab3bf49585c1e4e419"
FRESH_RECEIPT="c1362534edbee0bed23a3eb72486791fca8e23c92b0c52d5eec7b0449eb5fbec"
FBX_CATALOG_SHA="2846714d375eb2ebf7522b4b0267f520b73eaa982b191c1cf8380d25ba11f4ef"
MPC="/Game/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind"
MPC_SHA="743ead334fb1d0061f27ceca8042bd0a0b976e28cb9fa227a28fb3f82ff92555"
IDS={"nettle_plant","shrub_04","moss_01","dead_tree_trunk_02","root_cluster_01","shrub_02"}
PREFIX=PurePosixPath("Content/Foundry/StudioCC0")
def require(ok,msg):
    if not ok:raise RuntimeError(msg)
def checked_path(name):
    p=PurePosixPath(name)
    require(name==p.as_posix() and p.is_relative_to(PREFIX) and ".." not in p.parts and len(p.parts)>=5 and p.parts[3] in IDS and p.suffix in (".uasset",".uexp",".ubulk",".uptnl") and not any(":" in part or "\\" in part for part in p.parts),"Private package escaped reviewed StudioCC0 namespace")
    return p
def load_receipts(author_path,fresh_path,author_hash,fresh_hash):
    for p,h in ((author_path,author_hash),(fresh_path,fresh_hash)):
        require(S.sha(S.regular(S.ROOT,p))==h,"Exact reviewed actual native result changed")
    author=json.loads(author_path.read_text());fresh=json.loads(fresh_path.read_text())
    source=author.get("source","")
    require(author_hash==HELD_AUTHOR and fresh_hash==FRESH_RESULT and source==AUTHOR_SOURCE==fresh.get("source"),"Exact actual held author/audited fresh source identity required")
    require(author["status"]=="BLOCKED" and fresh["status"]=="NATIVE_FRESH_PASS_RUNTIME_UNQUALIFIED" and author["exit"]==fresh["exit"]==0 and author["publication_authority"] is fresh["publication_authority"] is False and author["manifest_sha256"]==fresh["source_manifest_sha256"]==MANIFEST,"Original held wrapper and independently successful audited fresh required")
    original=S.ROOT/("StudioCC0Author-"+source[:8])/"Project"
    root=S.ROOT/("StudioCC0Author-"+source[:8]+"-fresh-audited")/"Project"
    require(Path(author["project"])==original and Path(fresh["project"])==root and fresh["author_wrapper_retained"]=="BLOCKED" and fresh["held_author_wrapper_sha256"]==HELD_AUTHOR and fresh["held_author_native_log_sha256"]==HELD_AUTHOR_LOG and fresh["held_author_receipt_sha256"]==HELD_AUTHOR_RECEIPT,"Exact separately audited fresh input required")
    audit=fresh["audited_renderer_config"]
    require(audit["pre_sha256"]==author["identity"]["renderer_config_sha256"] and audit["post_sha256"]=="5773133a8f38de92ff34bd3bd726992ecca192141b420cd5e72234919cb82b6d" and audit["only_change"]=="generated Android file server editor USB-only config section; no renderer/importer changes","Exact audited editor-only config change required")
    for owner in (original,root):
        require(S.sha(S.regular(owner,owner/"Saved/StudioCC0Author.json"))==HELD_AUTHOR_RECEIPT and S.sha(S.regular(owner,owner/"Config/DefaultEngine.ini"))==audit["post_sha256"] and S.sha(S.regular(owner,owner/"StudioCC0Author.uproject"))==author["identity"]["descriptor_sha256"],"Actual audited source descriptor/config/author receipt differs")
    for record,expected,token in ((author,HELD_AUTHOR_LOG,"STUDIO_CC0_NATIVE_IMPORT_COMPLETE 31"),(fresh,FRESH_LOG,"STUDIO_CC0_FRESH_COMPLETE meshes=31 materials=6")):
        log=S.regular(S.ROOT,Path(record["native_log"]))
        require(S.sha(log)==record["native_log_sha256"]==expected and token in log.read_text(errors="replace"),"Actual native terminal proof missing")
    receipt=S.regular(root,root/"Saved/StudioCC0Fresh.json")
    require(Path(fresh["receipt"])==receipt and S.sha(receipt)==fresh["receipt_sha256"]==FRESH_RECEIPT,"Fresh receipt bytes changed")
    initial=json.loads((original/"Saved/StudioCC0Author.json").read_text());final=json.loads(receipt.read_text())
    require(final["status"]=="FRESH_NATIVE_ASSET_GRAPH_AND_PACKAGE_SEAL_PASS_RUNTIME_UNQUALIFIED" and final["source_manifest_sha256"]==MANIFEST and final["author_sha256"]==HELD_AUTHOR_RECEIPT and final["publication_authority"] is False and final["runtime_motion_contact_opacity_rendered"]=="NOT_RUN" and final["new_runtime_registered"] is False,"Fresh receipt must retain honest runtime gap")
    require(initial["private_files"]==final["private_files"] and len(final["native_rows"])==31 and len(final["materials"])==6 and len(final["private_files"])==59 and not final["installed_engine_dependency_seals"],"Fresh readback closure differs")
    return root,source,author,fresh,final
def validate_closure(final):
    files={}
    for row in final["private_files"]:
        name=row["package"];checked_path(name)
        require(name not in files and isinstance(row["bytes"],int) and row["bytes"]>0 and re.fullmatch("[a-f0-9]{64}",row["sha256"]),"Invalid duplicate or unknown package bytes")
        files[name]=row
    packages={"/Game/"+PurePosixPath(name).relative_to("Content").with_suffix("").as_posix() for name in files if name.endswith(".uasset")}
    require(len(packages)==final["native_package_count"] and final["existing_external_game_dependency"]=={"package":MPC,"sha256":MPC_SHA},"Exact existing wind owner/closure required")
    require(set(final["dependency_edges"])==packages|{MPC},"Fresh inspected dependency closure incomplete")
    for refs in final["dependency_edges"].values():
        require(all(dep in packages|{MPC} or dep.startswith(("/Script/","/Engine/")) for dep in refs),"Fresh closure references unknown external game content")
    catalog=S.regular(S.REPO,S.REPO/"Tools/WildwoodStudio/CC0FBXNativePalette.json")
    require(S.sha(catalog)==FBX_CATALOG_SHA,"Exact independent actual FBX transform catalog changed")
    native=json.loads(catalog.read_text())
    specs={(a["id"],m["node"]):m for a in native["rows"] for m in a["meshes"]}
    require(len(specs)==31 and native["source_candidate_lod0_count"]==28,"Actual FBX candidate catalog shape mismatch")
    rows=set();asset_ids=set();admitted=0;alternates=0
    for row in final["native_rows"]:
        key=(row["id"],row["source"]["node"]);require(key not in rows and key[0] in IDS,"Unknown native mesh source")
        require(row["source"]==specs.get(key),"Native fresh source differs from independent actual FBX transform")
        rows.add(key);asset_ids.add(key[0])
        for field in ("native_package","native_material"):
            package,sep,obj=row[field].rpartition(".")
            require(sep and package in packages and package.startswith("/Game/Foundry/StudioCC0/"+key[0]+"/") and obj==package.rsplit("/",1)[-1],"Actual mesh/material outside sealed package closure")
        eligibility=specs[key]["admission"];require(row["admission"]==eligibility,"Actual source eligibility changed")
        if eligibility=="catalogue_only_alternate_lod":
            require(key[0]=="dead_tree_trunk_02","Unexpected alternate LOD role");alternates+=1
        elif eligibility=="native_qualification_pending":admitted+=1
        else:raise RuntimeError("Unexpected source admission classification")
        require(row["runtime_visual_contact_motion"]=="NOT_TESTED" and row["fresh_simple_collision_count"]==row["fresh_convex_collision_count"]==0 and all(v>0 for v in row["fresh_bounds_cm"]),"Unqualified native geometry/collision metadata")
    require(rows==set(specs) and asset_ids==IDS and admitted==28 and alternates==3,"Fresh actual source role/candidate coverage incomplete")
    return files
def transfer(author_path,fresh_path,author_hash,fresh_hash,target_source):
    root,source,author,fresh,final=load_receipts(author_path,fresh_path,author_hash,fresh_hash)
    files=validate_closure(final);copy=S.PROJECT_ROOT/ORIGIN[:12];target=copy/"Project"
    receipt=S.regular(copy,copy/"studio-copy.json");old=json.loads(receipt.read_text())
    require(old["source"]==target_source and S.source_identity(target_source,target)==old["source_tree_sha256"] and old["saved_journey_authority"] is False and old["package_built"] is False,"Exact independent Studio source copy changed")
    mpc=Path(MPC.replace("/Game/","Content/")+".uasset")
    for owner in (root,target):require(S.sha(S.regular(owner,owner/mpc))==MPC_SHA,"Existing wind owner package differs")
    src=root.joinpath(*PREFIX.parts);dst=target.joinpath(*PREFIX.parts)
    require({p.relative_to(root).as_posix() for p in src.rglob("*") if p.is_file()}==set(files),"Fresh source contains unsealed package files")
    require(not dst.exists(),"Existing private StudioCC0 directory preserved; no overwrite or cleanup")
    result=copy/f"cc0-native-transfer-{source[:8]}.json"
    require(not result.exists(),"Exact transfer receipt already exists")
    total=sum(row["bytes"] for row in files.values())
    require(shutil.disk_usage(S.ROOT).free>=S.FLOOR+total,"Insufficient D reserve")
    for name,row in files.items():
        path=S.regular(root,root.joinpath(*checked_path(name).parts));require(path.stat().st_size==row["bytes"] and S.sha(path)==row["sha256"],"Fresh actual private package changed")
    # Only absent targets, exclusive writes paced through existing copy helper.
    for name,row in files.items():
        part=checked_path(name);S.copy_exact(root.joinpath(*part.parts),target.joinpath(*part.parts),row["sha256"],row["bytes"],target)
    require({p.relative_to(target).as_posix() for p in dst.rglob("*") if p.is_file()}==set(files),"Copied package closure mismatch")
    out={"status":"PRIVATE_CC0_ASSET_COPY_PASS_RUNTIME_UNQUALIFIED","source":source,"target_source":target_source,"target_copy_receipt_sha256":S.sha(receipt),"target_project":str(target),"manifest_sha256":MANIFEST,"actual_author_result":str(author_path),"actual_author_result_sha256":author_hash,"actual_fresh_result":str(fresh_path),"actual_fresh_result_sha256":fresh_hash,"fresh_receipt":fresh["receipt"],"fresh_receipt_sha256":fresh["receipt_sha256"],"mesh_count":31,"candidate_lod0_count":28,"catalogue_alternate_lod_count":3,"source_ids":sorted(IDS),"private_files":list(files.values()),"byte_count":total,"existing_external_game_dependency":{"package":MPC,"sha256":MPC_SHA},"runtime_registered":False,"runtime_render_contact_motion":"NOT_RUN","publication_authority":False}
    with result.open("x",encoding="utf8",newline="\n") as f:json.dump(out,f,indent=2)
    return {"receipt":str(result),"sha256":S.sha(result),"result":out}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--author-result",required=True,type=Path);p.add_argument("--fresh-result",required=True,type=Path);p.add_argument("--author-result-sha256",required=True);p.add_argument("--fresh-result-sha256",required=True);p.add_argument("--target-sha",required=True);p.add_argument("--owner-exact-private-asset-transfer-reviewed",required=True,action="store_true");a=p.parse_args()
    os.environ["UNWRITTEN_D_BUILD"]="1";import Package as P
    with P.lock("worker"):
        require(not P.playing() and not foreign_native() and not P.ACTIVE.exists() and not P.PENDING.exists(),"Existing player/native/queue active")
        print(json.dumps(transfer(a.author_result,a.fresh_result,a.author_result_sha256,a.fresh_result_sha256,a.target_sha),indent=2))
if __name__=="__main__":main()
