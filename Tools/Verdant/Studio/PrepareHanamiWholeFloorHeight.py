"""Exact four 16-bit source maps -> periodic three-tier whole-floor field.
Default read-only, never writes source/runtime, no native/renderer launch.
"""
import argparse,hashlib,json
from pathlib import Path
import numpy as np
from PIL import Image
SOURCES=(
 ("Ground037","StudioGroundCC0-20261224/Ground037_2K-PNG_Displacement.png","4b2bb93973390c7be7a32b774a3c03726860bf753006ff0b177854bb64c9b395",2.1),
 ("forest_leaves_02","ForestOrganicScanStudy/forest_leaves_02/forest_leaves_02_disp_2k.png","97a110abde191c2cf1dd30cf93c169c9e4395792568a4a7dd3757571f5a704bd",3.001),
 ("Moss001","StudioGroundCC0-20261224/Moss001_2K-PNG_Displacement.png","aa75108a69697defdcd74e08a36535330da974e243fc9b58aa14ce0dba54abc0",.45),
 ("Grass001","HanamiGrass001PBR2K01/Grass001_2K-PNG_Displacement.png","866c1780dd28a7d88bfd15a5030e56b0a3ef9336d73e7cd7940af2714e406619",1.4))
def prepare(root):
 result=[];proof=[]
 for role,name,sha,metres in SOURCES:
  p=root/name;assert p.resolve()==p and hashlib.sha256(p.read_bytes()).hexdigest()==sha
  with Image.open(p) as im:
   assert im.size==(2048,2048) and im.mode in ("I;16","I;16B")
   pixels=np.asarray(im,dtype=np.float64)
  # Exact original uint16 values; fixed-centred 16x16 area reduction, then
  # periodic separable box filter per actual physical mesh sampling pitch.
  base=pixels.reshape(128,16,128,16).mean(axis=(1,3))
  filters=[]
  for pitch in (.125,.0625,.03125):
   radius=max(0,round(.5*pitch*128/metres));n=2*radius+1
   q=sum(np.roll(base,i,axis=1) for i in range(-radius,radius+1))/n
   q=sum(np.roll(q,i,axis=0) for i in range(-radius,radius+1))/n
   data=np.rint(q).astype("<u2").tobytes()
   result.append(data);filters.append(dict(pitch_m=pitch,box_samples=n,sha256=hashlib.sha256(data).hexdigest(),minimum=float(q.min()),maximum=float(q.max())))
  proof.append(dict(role=role,source_sha256=sha,tile_m=metres,filters=filters))
 data=b"".join(result);assert len(data)==4*3*128*128*2
 return data,dict(status="EXACT_FOUR_SOURCE_WHOLE_FLOOR_HEIGHT16_PREPARED",field_sha256=hashlib.sha256(data).hexdigest(),field_sha1=hashlib.sha1(data).hexdigest(),bytes=len(data),actual_relative_source=True,vertical_calibrated=False,roles=proof,release_eligible=False)
if __name__=="__main__":
 p=argparse.ArgumentParser();p.add_argument("--root",type=Path,required=True);p.add_argument("--output",type=Path);p.add_argument("--emit-owner-reviewed",action="store_true");a=p.parse_args()
 data,proof=prepare(a.root)
 if a.emit_owner_reviewed:
  assert a.output and a.output.resolve()==a.output and a.output.name=="StudioHanamiWholeFloorHeight16.raw" and a.output.parent.name=="Saved" and "-WholeFloorGeometry-" in a.output.parent.parent.name and a.output.is_relative_to(a.root/"Tests")
  with a.output.open("xb") as f:f.write(data)
 else:assert not a.output
 print(json.dumps(proof,indent=2))
