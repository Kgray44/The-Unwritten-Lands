"""Generate only an explicit private Studio CC0 review catalog after exact
actual native fresh transfer. Alternate log LODs remain catalogue-only. No runtime
production role admission; no licensed binary is read into Git.
"""
from pathlib import Path
import argparse,json,re,math
from StudioProject import ROOT,REPO,regular,sha
from StudioCC0Transfer import validate_closure
def require(ok,msg):
    if not ok:raise RuntimeError(msg)
def string(value):
    require(re.fullmatch("[A-Za-z0-9_./-]+",value),"Unexpected native source string")
    return 'TEXT("'+value+'")'
def generate(receipt_path,digest):
    require(sha(regular(ROOT,receipt_path))==digest,"Exact reviewed transfer receipt changed")
    transfer=json.loads(receipt_path.read_text())
    require(transfer["status"]=="PRIVATE_CC0_ASSET_COPY_PASS_RUNTIME_UNQUALIFIED" and transfer["runtime_registered"] is False and transfer["runtime_render_contact_motion"]=="NOT_RUN","Runtime-unqualified private transfer required")
    fresh=regular(ROOT,Path(transfer["fresh_receipt"]));require(sha(fresh)==transfer["fresh_receipt_sha256"],"Actual fresh native receipt changed")
    final=json.loads(fresh.read_text());files=validate_closure(final)
    require(transfer["private_files"]==list(files.values()),"Transfer closure differs from actual verified fresh files")
    target=Path(transfer["target_project"])
    for name,row in files.items():
        p=regular(target,target/name);require(p.stat().st_size==row["bytes"] and sha(p)==row["sha256"],"Actual transferred private package changed")
    rows=[]
    priority={"dead_tree_trunk_02":0,"root_cluster_01":1,"shrub_02":2,"shrub_04":3,"nettle_plant":4,"moss_01":5}
    for row in sorted(final["native_rows"],key=lambda row:(priority[row["id"]],row["source"]["node"])):
        if row["admission"]=="catalogue_only_alternate_lod":
            require(row["id"]=="dead_tree_trunk_02","Unexpected alternate LOD")
            continue
        require(row["admission"]=="native_qualification_pending","Unexpected source admission")
        bounds=row["fresh_bounds_cm"];require(len(bounds)==3 and all(math.isfinite(x) and x>0 for x in bounds),"Invalid actual native bounds")
        living=row["id"] in ("nettle_plant","moss_01","shrub_02","shrub_04")
        rows.append("    {"+",".join([string(row["id"]),string(row["source"]["node"]),string(row["native_package"]),string(row["native_material"]),*(format(x,".9g") for x in bounds),str(row["fresh_lod0_triangles"]),str(living).lower()])+"},")
    require(len(rows)==28,"Exact LOD0 native review count required")
    path=REPO/"Source/UnwrittenLands/WildwoodStudio/StudioCC0TrialCatalog.h"
    before=path.read_text();require('CC0TrialSourceCount=0;' in before and 'CC0TrialTransferHash=TEXT("");' in before,"Current exact empty catalog required")
    text='#pragma once\n#include "CoreMinimal.h"\nnamespace WildwoodStudio\n{\nstruct FCC0TrialSource {const TCHAR* Id;const TCHAR* Node;const TCHAR* Mesh;const TCHAR* Material;double X,Y,Z;int32 Triangles;bool Living;};\n// Exact actual fresh native receipt paths for private visual review only.\ninline constexpr const TCHAR* CC0TrialTransferHash='+string(digest)+';\ninline constexpr int32 CC0TrialSourceCount=28;\ninline constexpr FCC0TrialSource CC0TrialSources[28]={\n'+"\n".join(rows)+'\n};\n}\n'
    path.write_text(text,newline="\n")
    print("Generated 28 exact actual imported LOD0 private review rows; 3 alternate log LODs excluded. Runtime visual motion/contact still not qualified.")
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--transfer-receipt",type=Path,required=True);p.add_argument("--transfer-sha256",required=True);p.add_argument("--owner-exact-private-review-catalog-reviewed",required=True,action="store_true")
    a=p.parse_args();generate(a.transfer_receipt,a.transfer_sha256)
if __name__=="__main__":main()
