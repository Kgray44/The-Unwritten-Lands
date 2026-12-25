"""Re-audit the exact retired technical route after correcting the cardinal
allocation schema. The original native wrapper failure stays immutable.
No native launch, no optical branch motion or force-solver acceptance.
"""
import json,sys
from pathlib import Path
from StudioProject import ROOT,REPO,regular,sha,source_identity
import StudioNative as N

COMMIT="4c9abc5ad91f6e8141fadde10b25c95d3ade5318"
TAG="studio-native-4c9abc5a-professional-base"
FAILED="d0c1908ceab5b3217b7ef75e2ec1292900f7e2a59f88434be4de4f05f945040c"
LOG="bbbf1244d1630993e738c7420f6363bb10a3719cec6609751794dc0f4a878eb8"
COPY="b80f2d022127d148f6f788583cb1f4e09bc8861956d7893b2e8379be300834b7"
DLL="c9fc2e5536d8c9d4cf804a1edd3027006d61d50e1964607cab8be6d776d94d1e"

def require(ok,msg):
    if not ok:raise RuntimeError(msg)

def replay():
    f=regular(ROOT,ROOT/"Evidence"/(TAG+"-result.json"))
    log=regular(ROOT,ROOT/"Evidence"/(TAG+"-Game.log"))
    require(sha(f)==FAILED and sha(log)==LOG,"Original actual failure/log changed")
    old=json.loads(f.read_text())
    require(old["status"]=="FAIL" and old["error"]=="Actual source budget/metadata mismatch" and old["source"]==COMMIT and old["editor_exit"]==old["game_exit"]==0 and old["copy_receipt_sha256"]==COPY and old["editor_dll_sha256"]==DLL,"Exact failed actual wrapper required")
    work=Path(old["project"]);copy=regular(ROOT,work.parent/"studio-copy.json")
    receipt=json.loads(copy.read_text())
    require(sha(copy)==COPY and receipt["source"]==COMMIT and source_identity(COMMIT,work)==receipt["source_tree_sha256"] and sha(regular(work,work/"Binaries/Win64/UnrealEditor-UnwrittenLands.dll"))==DLL,"Actual retired native input/DLL changed")
    profile=Path(old["profile"])
    route=N.inspect(log,profile,COMMIT,"professional-base",0,True,True)
    require(route["images"]==old["images"] and route["terrain_digest"]==old["terrain_digest"],"Actual rendered frames/world identity differ")
    raw=log.read_text(errors="replace")
    sys.path.insert(0,str(REPO/"Tests/WildwoodStudio"))
    from WindBatchEvidence import inspect as inspect_wind
    wind=inspect_wind(raw,("ArrivalCold","ArrivalSettled","ReentryCold","ReentrySettled"),2)
    light=N.inspect_light(raw,False,False,False)
    require(all(not row["renderer_capacity_error"] if "renderer_capacity_error" in row else True for row in [wind]),"Renderer failure")
    result={**old,**route,"original_status":"FAIL","original_error":old["error"],"original_result_sha256":FAILED,"original_log_sha256":LOG,"offline_reaudit_only":True,
            "actual_shared_wind":wind,"actual_lighting":light,"branch_motion_acceptance":False,"force_solver_qualified":False,"publication_authority":False}
    result.pop("error",None)
    dst=ROOT/"Evidence"/(TAG+"-replay-result.json")
    with dst.open("x",encoding="utf8",newline="\n") as out:json.dump(result,out,indent=2)
    return {"result":str(dst),"sha256":sha(dst),"status":result["status"],"transforms":[x["transforms"] for x in wind["lifetimes"]],"optical_branch_motion_claim":False}
if __name__=="__main__":print(json.dumps(replay(),indent=2))
