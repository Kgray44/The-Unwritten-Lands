"""Private actual wind proof review plates (source-only, no artifact upload)."""
import argparse,hashlib,json
from pathlib import Path
from PIL import Image,ImageDraw,ImageFont

def sha(path):
    with path.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()

def make(proof_path,out):
    proof=json.loads(Path(proof_path).read_text(encoding="utf-8"))
    source=Path(proof["profile"]).resolve()
    output=Path(out).resolve()
    if source.drive.upper()!="D:" or output.drive.upper()!="D:":raise ValueError("Private native evidence stays on D:")
    if source==output or output.is_relative_to(source):raise ValueError("Review output must be separate from native profile")
    output.mkdir(parents=True,exist_ok=False)
    colors={"root":"#ffce7a","trunk":"#fa88c4","crown_left":"#70dfba","crown_right":"#a2dcff"}
    for row in proof["results"]:
        frames=row.get("frames",[])
        if len(frames)!=6:raise ValueError("Exact paired native wind frame set missing")
        plate=Image.new("RGB",(1500,720),"#142018");draw=ImageDraw.Draw(plate)
        name=row["asset"].split("/")[-1].split(".")[0]
        draw.text((20,12),name+"  |  "+row["status"],fill="#f4eddd")
        for i,record in enumerate(frames):
            path=Path(record["path"]).resolve()
            if not path.is_relative_to(source) or sha(path)!=record["sha256"]:raise ValueError("Raw native screenshot identity mismatch")
            with Image.open(path) as im:
                img=im.convert("RGB")
                if img.size!=(1600,900):raise ValueError("Actual native screenshot size changed")
                ov=ImageDraw.Draw(img)
                for region,box in row.get("regions",{}).items():
                    ov.rectangle(box,outline=colors[region],width=4)
                img.thumbnail((490,276))
            x=8+(i%3)*498;y=55+(i//3)*327
            plate.paste(img,(x,y))
            draw.text((x+8,y+278),("CALM" if i<3 else "BREEZE")+" - native frame "+str(i%3+1),fill="#e4d7bd")
        plate.save(output/(name+".png"))
    (output/"review.json").write_text(json.dumps({"source_proof_sha256":sha(proof_path),"species":len(proof["results"]),"private_visual_review_only":True},indent=2))
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("proof",type=Path);p.add_argument("output",type=Path);a=p.parse_args();make(a.proof,a.output)
