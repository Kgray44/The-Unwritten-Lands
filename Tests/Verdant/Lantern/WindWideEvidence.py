"""Independent wide-displacement diagnostic, never rewrites a gate verdict."""
import hashlib,json,sys
from pathlib import Path
from WindRendered import gray,patch_motion,summarize

def measure_pair(first,second,crops):
    a,b=gray(first),gray(second)
    return {name:{"narrow":summarize(patch_motion(a,b,box,radius=7)),
                  "wide":summarize(patch_motion(a,b,box,radius=21))}
            for name,box in crops.items()}

def inspect(proof_path):
    source=json.loads(Path(proof_path).read_text(encoding="utf-8"));result=[]
    for row in source.get("results",[]):
        if not row.get("regions") or len(row.get("frames",[]))!=6:continue
        profile=Path(source["profile"]).resolve()
        frames=[]
        for frame in row["frames"]:
            path=Path(frame["path"]).resolve()
            if not path.is_relative_to(profile):raise ValueError("Native wind frame path outside private profile")
            with path.open("rb") as f:
                if hashlib.file_digest(f,"sha256").hexdigest()!=frame["sha256"]:raise ValueError("Native frame identity changed")
            frames.append(path)
        result.append({"asset":row["asset"],"original_verdict":row["status"],"pairs":{
            state:[measure_pair(a,b,row["regions"]) for a,b in zip(part,part[1:])]
            for state,part in (("calm",frames[:3]),("breeze",frames[3:]))}})
    return {"original_status":source["status"],"witnesses":result,
            "policy":"Independent native image diagnostic; no gate approval or owner motion claim."}
if __name__=="__main__":print(json.dumps(inspect(sys.argv[1]),indent=2))
