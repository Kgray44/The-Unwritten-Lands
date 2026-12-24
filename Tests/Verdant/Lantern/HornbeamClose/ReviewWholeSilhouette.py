"""Independent analysis of original 48 actual main viewport frames.
Same-row background difference is qualitative silhouette evidence; never
convert it into accepted branch movement or retroactively change the gate.
"""
import hashlib,json,sys
from pathlib import Path
import numpy as np
from PIL import Image
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def mask(a,box):
    x0,y0,x1,y1=box
    bg=np.median(np.concatenate((a[y0:y1,128:240],a[y0:y1,1296:1408]),axis=1),axis=1)
    return np.abs(a[y0:y1,x0:x1]-bg[:,None,:]).max(2)>30
def inspect(receipt,folder):
    receipt=Path(receipt);j=json.loads(receipt.read_text());folder=Path(folder);out=[]
    assert j["status"]=="MEASURED_MAIN_VIEWPORT_PENDING_VISUAL_REVIEW"
    for i,r in enumerate(j["witness"]["rows"]):
        assert not r["candidate_motion_observed"]
        paths={x["file"]:folder/x["file"] for x in r["frames"]}
        for x in r["frames"]:assert sha(paths[x["file"]])==x["sha256"]
        arms={}
        for arm in (0,1):
            states={}
            for state in (0,1):
                stats=[]
                for k in range(3):
                    a,b=[np.asarray(Image.open(paths[f"tree{i}-state{state}-frame{n}-shadow{arm}.png"]).convert("RGB"),dtype=np.int16) for n in (k,k+1)]
                    q={}
                    for name in ("crown_left","crown_right","root"):
                        x=r["regions"][name];ma,mb=mask(a,x),mask(b,x)
                        q[name]={"foreground_fraction":float(ma.mean()),"foreground_xor_over_union":float(np.count_nonzero(ma^mb)/max(1,np.count_nonzero(ma|mb)))}
                    stats.append(q)
                states[str(state)]=stats
            arms[str(arm)]=states
        out.append({"asset":r["geometry"]["asset"],"original_motion_gate":r["candidate_motion_observed"],"silhouette_changes":arms})
    return {"status":"MEASURED_WHOLE_SILHOUETTE_CORROBORATION_NOT_MOTION_QUALIFICATION","source_receipt_sha256":sha(receipt),"specimens":out,"release_eligible":False,"caution":"Background/alpha/shading and low-root foliage contaminate masks. No wood-only deformation or new qualification."}
if __name__=="__main__":print(json.dumps(inspect(*sys.argv[1:]),indent=2))
