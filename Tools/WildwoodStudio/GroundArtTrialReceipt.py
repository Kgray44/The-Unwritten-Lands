"""Generate pinned native trial source only after actual author/fresh and explicit approval.
Never imports or copies assets, never grants publication or native release.
"""
from pathlib import Path
import argparse,hashlib,json,re
from GroundArtSource import MANIFEST,FBX,MPC_SHA,ROLES,sha,load,NATIVE_ROOT
def digest1(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha1").hexdigest()
def quote(s):
    assert re.fullmatch(r"[A-Za-z0-9_./]+",s),s
    return 'TEXT("'+s+'")'
def exact_relative(root,path):
    q=root/path
    assert q.resolve()==q and q.is_file() and not q.is_symlink()
    return q
def make(author_dir,stage,attempt,review,out,receipt_out):
    author_dir=author_dir.resolve();stage=stage.resolve()
    work=Path(r"D:\UnwrittenLands").resolve()
    assert author_dir.parent==work and author_dir.name.startswith("StudioGroundArtNativeAuthor-")
    assert stage.is_relative_to(work) and stage!=author_dir
    assert re.fullmatch(r"[a-z0-9-]{1,24}",attempt)
    assert review.resolve().is_relative_to(work/"Evidence") and review.resolve()==review
    author=exact_relative(author_dir,"Saved/GroundArtAuthor.json")
    fresh=exact_relative(author_dir,"Saved/GroundArtFresh.json")
    a=load(author);f=load(fresh);r=load(review)
    assert a["status"]=="AUTHORED_NATIVE_PENDING_FRESH"
    assert f["status"]=="FRESH_NATIVE_ASSET_GRAPH_VERIFIED_PENDING_RENDER"
    assert a["source_manifest_sha256"]==f["source_manifest_sha256"]==MANIFEST
    assert a["source_fbx_sha256"]==f["source_fbx_sha256"]==FBX and f["author_sha256"]==sha(author)
    assert f["publication_authority"] is False and f["release_eligible"] is False
    assert f["runtime_visual_motion_contact"]=="NOT_RUN"
    assert r["approved_for_private_native_trial"] is True and r["fresh_sha256"]==sha(fresh)
    assert r["author_sha256"]==sha(author) and r["approved_destination_stage"]==str(stage)
    assert r["approved_trial_attempt"]==attempt
    assert a["files"]==f["files"] and len(f["rows"])==len(a["rows"])==13
    assert f["MPC_sha256"]==MPC_SHA and set(f["materials"])==set(ROLES)
    rows=[]
    for role,count in ((k,v[0]) for k,v in ROLES.items()):
        specs=sorted((x for x in f["rows"] if x["id"]==role),key=lambda x:x["source"]["node"])
        assert len(specs)==count
        material=f["materials"][role]
        assert material["opaque_geometry"] is True and material["rooted_WPO_graph_verified"] is ROLES[role][1]
        assert material["actual_rendered_motion"]=="NOT_RUN" and len(material["textures"])==3
        for row in specs:
            prior=[x for x in a["rows"] if x["id"]==role and x["source"]["node"]==row["source"]["node"]]
            assert len(prior)==1
            assert all(prior[0][k]==row[k] for k in ("id","source","native_package","material","triangles","material_slots","lod0_sections"))
            assert all(abs(x-y)<.01 for key in ("dimensions_cm","center_cm") for x,y in zip(prior[0][key],row[key]))
            assert abs(prior[0]["min_z_cm"]-row["min_z_cm"])<.01
            package=row["native_package"].rsplit(".",1)[0]
            assert package.startswith(NATIVE_ROOT+"/"+role+"/StaticMeshes/")
            assert row["material"]==material["material"] and row["triangles"]==row["source"]["triangles"]
            dims=[float(v)*.01 for v in row["dimensions_cm"]]
            assert all(0.<v<2. for v in dims)
            assert row["material_slots"]>0 and row["lod0_sections"]
            assert all(q["section"]==i and 0<=q["material_slot"]<row["material_slots"] for i,q in enumerate(row["lod0_sections"]))
            rows.append((package,row["material"],*dims,row["min_z_cm"],row["triangles"],row["material_slots"]))
    seals=[]
    for row in f["files"]:
        name=row["package"]
        assert name.startswith("Content/Foundry/StudioGroundArtCC0/") and ".." not in name
        assert Path(name).suffix in (".uasset",".uexp",".ubulk",".uptnl")
        src=exact_relative(author_dir,name);dst=exact_relative(stage,name)
        assert src.stat().st_size==dst.stat().st_size==row["bytes"] and sha(src)==sha(dst)==row["sha256"]
        seals.append((name,digest1(dst),row["sha256"]))
    assert len(seals)==len(set(x[0] for x in seals)) and len([x for x in seals if x[0].endswith(".uasset")])==25
    mpc="Content/Foundry/RuntimeFoliage/LivingGround/MPC_LivingGroundWind.uasset"
    for root in (author_dir,stage):assert sha(exact_relative(root,mpc))==MPC_SHA
    seals.append((mpc,digest1(exact_relative(stage,mpc)),MPC_SHA))
    assert set(f["dependency_edges"])=={"/Game/"+Path(x[0]).relative_to("Content").with_suffix("").as_posix() for x in seals if x[0].endswith(".uasset")}
    receipt={"status":"APPROVED_PRIVATE_GROUND_ART_NATIVE_TRIAL_PENDING_RENDER","manifest_sha256":MANIFEST,"author_sha256":sha(author),"fresh_sha256":sha(fresh),"approval_sha256":sha(review),"attempt":attempt,"stage":str(stage),"records":rows,"sealed_files":seals,"runtime_release_authority":False}
    output=receipt_out
    for target in (output,out):
        assert target.resolve()==target and target.parent==work/"Evidence" and not target.exists()
    assert output!=out
    data=(json.dumps(receipt,sort_keys=True,separators=(",",":"))+"\n").encode()
    lines=["#pragma once",'#include "CoreMinimal.h"',"namespace WildwoodStudio::ForestArt::GroundArtTrial {",
    "// Real native fresh graph + explicit isolated private trial. Not release authority.",
    "inline constexpr TCHAR SourceManifest[]="+quote(MANIFEST)+";",
    "inline constexpr unsigned ApprovedCount=13;",
    "inline constexpr TCHAR ReceiptSHA1[]="+quote(hashlib.sha1(data).hexdigest())+";",
    "inline constexpr TCHAR ReceiptSHA256[]="+quote(hashlib.sha256(data).hexdigest())+";",
    "struct Source {const TCHAR* Package;const TCHAR* Material;double WidthM,DepthM,HeightM,RootZCm;unsigned Triangles,Slots;};",
    "inline constexpr Source Sources[13]={"]
    for row in rows:lines.append("    {"+",".join([quote(row[0]),quote(row[1])]+[f"{v:.10f}" for v in row[2:6]]+[str(v) for v in row[6:]])+"},")
    lines.extend(["};","struct Seal {const TCHAR* File;const TCHAR* SHA1;};","inline constexpr unsigned SealCount="+str(len(seals))+";",
                  "inline constexpr Seal Seals[]={"])
    for name,h,_ in seals:lines.append("    {"+quote(name)+","+quote(h)+"},")
    lines.extend(["};","}"])
    with output.open("xb") as handle:handle.write(data)
    with out.open("x",encoding="utf8",newline="\n") as handle:handle.write("\n".join(lines)+"\n")
    print("Exact private receipt and candidate pin generated; independent native trial still required.")
if __name__=="__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    for x in ("author-dir","stage","review","out","receipt-out"):parser.add_argument("--"+x,required=True,type=Path)
    parser.add_argument("--attempt",required=True)
    make(**vars(parser.parse_args()))
