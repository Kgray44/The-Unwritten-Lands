"""Private offline annotated actual raster review; not radiometric transport."""
import argparse,hashlib,json
from pathlib import Path
import numpy as np
from PIL import Image

def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def metric(im, box):
    x,y,X,Y=box
    assert all(isinstance(k,int) for k in box) and 0<=x<X<=1280 and 0<=y<Y<=720 and (X-x)*(Y-y)>=100
    v=im[y:Y,x:X];l=v@np.array([.2126,.7152,.0722])
    return dict(count=int(l.size),p10=float(np.quantile(l,.1)),p50=float(np.median(l)),p90=float(np.quantile(l,.9)),near_black=float((l<.03).mean()),near_white=float((l>.97).mean()),clipping=float((v.max(2)>=254/255).mean()),chroma=float(np.median(v.max(2)-v.min(2))))

def review(receipt,annotation):
    r=json.loads(Path(receipt).read_bytes());a=json.loads(Path(annotation).read_bytes())
    assert r["status"]=="MEASURED_MATCHED_SHAFT_PHASE_PENDING_ANNOTATED_ART_REVIEW" and r["release_eligible"] is False
    assert a["receipt_sha256"]==sha(receipt) and a["reviewed_actual_geometry"] is True
    out={"status":"ACTUAL_SDR_SHAFT_ROI_REVIEW_PENDING_MANUAL_VERDICT","release_eligible":False,"receipt_sha256":sha(receipt),"annotations_sha256":sha(annotation),"scope":"encoded SDR, not physical radiance, source selection annotated on baseline before trial comparison","views":{}}
    assert set(a["views"])=={"ForestWide","ForestShaft","BankWide"}
    for label,boxes in a["views"].items():
        assert set(boxes)=={"shaft","adjacent_clear_air","deep_shade","bright_sky"}
        scene="Forest" if label.startswith("Forest") else "Bank";shot=label[len(scene):]
        result={}
        for arm in ("Control20","Phase45"):
            row=r["arms"][arm]["scenes"][scene]["shots"][shot]["image"]
            p=Path(row["path"]);assert sha(p)==row["sha256"]
            im=np.array(Image.open(p).convert("RGB"),dtype=np.float64)/255
            assert im.shape==(720,1280,3)
            vals={role:metric(im,box) for role,box in boxes.items()}
            result[arm]={"image_sha256":sha(p),"roi":vals,"shaft_minus_clear_air_p50":vals["shaft"]["p50"]-vals["adjacent_clear_air"]["p50"]}
        out["views"][label]=result
    return out

if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("receipt");p.add_argument("annotations");p.add_argument("output");args=p.parse_args()
    with open(args.output,"x",encoding="utf8") as f:json.dump(review(args.receipt,args.annotations),f,indent=2)
