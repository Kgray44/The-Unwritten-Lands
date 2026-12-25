"""Exact read-only source-stage admission for an independent rock projection trial."""
import json
from pathlib import Path
from StudioGroundInputs import verify_stage,sha,exact
from StudioTileableRockInputs import CACHE,PLAN,FOLDER as SOURCE_FOLDER,effective_rock_sources,check_texture
ROOT=Path(r"D:\UnwrittenLands")
DONOR=ROOT/"WildwoodStudioTileableRockAuthor"
STAGE=ROOT/"WildwoodStudioTileableRockProjectionAuthor"
FOLDER="/Game/Foundry/StudioTerrain/TileableRockProjection"
MASTER=FOLDER+"/M_WildwoodStudioGroundTileableRockProjection"
INSTANCE=FOLDER+"/MI_WildwoodStudioGroundTileableRockProjection"
ORIGINAL=ROOT/"Evidence/studio-tileable-rock-author-fresh-result.json"
FRESH=ROOT/"Evidence/studio-tileable-rock-fresh-provenance-recovery-result.json"
AUTHOR_SHA="842129d3ee9fbdd9b9f10b7972dba645aea14bf29c1197550855c0066ad7e97f"
FRESH_SHA="cc730dd5f4e80bd430262a6de85d863903e9aee502d516cf212bebb7f9b53bd8"
WRAPPER_SHA="f136c8841c823ef253c1610122e98f850c6e09c09e2514e3f6bc1928fe313072"
def read(p):return json.loads(p.read_bytes())
def verify_inputs(root):
    assert root==STAGE and root.resolve()==STAGE and root.parent==ROOT
    base=verify_stage(root);plan=read(PLAN)
    assert sha(ORIGINAL)=="404d758b8ef0ffc9ac3f96738ca8b4b03a66bee2eb7fe26e9ce1243d017ea4fe" and sha(FRESH)==WRAPPER_SHA
    wrapper=read(FRESH)
    a=DONOR/"Saved/StudioTileableRock/author.json";f=DONOR/"Saved/StudioTileableRock/fresh.json"
    assert sha(a)==AUTHOR_SHA and sha(f)==FRESH_SHA
    author,fresh=read(a),read(f)
    assert wrapper["status"]==fresh["status"]=="FRESH_NATIVE_GRAPH_VERIFIED_PENDING_RENDER" and wrapper["original_assets_unchanged"]
    assert wrapper["author_receipt_sha256"]==fresh["author_sha256"]==AUTHOR_SHA and wrapper["fresh_receipt_sha256"]==FRESH_SHA
    assert not wrapper["release_eligible"] and not wrapper["native_render_accepted"]
    assert fresh["source_metadata_correction"]["author_receipt_unchanged"] and fresh["source_height_provenance"]["Rock"]["mismatch_pixels"]=={"R":0,"G":0,"B":0}
    assert author["files"]==wrapper["private_derivatives"] and len(author["files"])==5
    for row in author["files"]:
        path=root/row["package"];assert path.resolve()==path
        exact(path,row);exact(DONOR/row["package"],row)
    bindings={**base["texture_bindings"],**{k:SOURCE_FOLDER+"/"+v["name"] for k,v in plan["bindings"].items()}}
    assert len(bindings)==15 and bindings==author["texture_bindings"]
    assert effective_rock_sources(base,plan,bindings)==fresh["source_height_provenance"]
    prov=read(CACHE/"provenance.json");assert sha(CACHE/"provenance.json")==plan["provenance_sha256"]
    for row in [*prov["raw"].values(),prov["packed_orh"]]:
        q=CACHE/row["file"];assert q.stat().st_size==row["bytes"] and sha(q)==row["sha256"]
    return {"source_plan_sha256":base["plan_sha256"],"source_wrapper_sha256":WRAPPER_SHA,"source_author_sha256":AUTHOR_SHA,"source_fresh_sha256":FRESH_SHA,"source_height_provenance":fresh["source_height_provenance"],"texture_bindings":bindings,"source_private_packages":author["files"],"source_provenance_sha256":plan["provenance_sha256"]}
