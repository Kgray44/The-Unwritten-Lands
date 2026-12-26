"""Offline review of real UE5.9 deferred desktop model-6 CustomData.
Not a measurement of leaf spectral transmission, outgoing light, or foliage
identity. Regions are frozen from a real paired image by the reviewer.
UE5.9 DeferredShadingCommon.ush Encode/DecodeSubsurfaceColor: sqrt/square.
ShadingModelsMaterial.ush model6 stores EncodedSubsurfaceColor RGB and
Opacity in A. Native packed BGRA is only accepted with same-frame metadata.
"""
import argparse,hashlib,json,re
from pathlib import Path
import numpy as np
W,H=1280,720
def decode(b,d,z):
 if b.shape!=d.shape or b.ndim!=3 or b.shape[2]!=4 or z.shape!=b.shape[:2]:raise ValueError("exact plane dimensions")
 if not np.isfinite(z).all() or np.any(z<0) or np.any(z>1):raise ValueError("actual native depth range")
 model=b[:,:,3]&15
 mask=(model==6)&(z>0)
 # Native PF_B8G8R8A8 byte order; actual D is explicitly non-sRGB.
 rgb=d[:,:,[2,1,0]].astype(np.float64)/255.
 return mask,rgb*rgb,d[:,:,3].astype(np.float64)/255.
def metric(mask,sss,opacity):
 n=int(mask.sum())
 if n==0:return dict(model6_pixels=0,status="HOLD_NO_VISIBLE_FOLIAGE")
 a=sss[mask];op=opacity[mask]
 return dict(model6_pixels=n,status="ACTUAL_MATERIAL_INPUT_ONLY",sss_linear_p10=np.quantile(a,.10,axis=0).tolist(),sss_linear_p50=np.quantile(a,.50,axis=0).tolist(),sss_linear_p90=np.quantile(a,.90,axis=0).tolist(),sss_zero_rgb_fraction=float(np.mean(np.max(a,axis=1)==0.)),opacity_p10_p50_p90=np.quantile(op,[.1,.5,.9]).tolist(),outgoing_radiance_measured=False,leaf_spectral_transmittance_measured=False,source_identity_inferred=False)
def digest(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def real(profile,log,roi):
 txt=log.read_text(encoding="utf8",errors="replace")
 pats=(r"STUDIO_HANAMI_SUBSTRATE_WIDE_MATERIAL scene=Forest frame=(\d+) format=2 srgb=0 width=1280 height=720 packed_native=1 metallic_specular_roughness_shading_model=1 decoded=0 no_light_change=1 release=0",
       r"STUDIO_HANAMI_FOLIAGE_TRANSMISSION_PLANE scene=Forest frame=(\d+) format=2 srgb=0 width=1280 height=720 packed_native=1 custom_data=1 same_primary_family=1 decoded=0 material_response_pending=1 release=0")
 rows=[re.findall(p,txt) for p in pats]
 if any(len(x)!=1 for x in rows) or rows[0]!=rows[1]:raise ValueError("one exact matching native primary-family B and D witness required")
 folder=profile/"Saved/Screenshots";stem="SubstrateWideForestMode0"
 paths={k:folder/(stem+s+".bin") for k,s in (("b","B"),("d","D"),("depth","DepthR32"))}
 for p in paths.values():
  if p.stat().st_size!=W*H*4:raise ValueError("actual exact packed native bytes")
 b=np.fromfile(paths["b"],dtype=np.uint8).reshape(H,W,4);d=np.fromfile(paths["d"],dtype=np.uint8).reshape(H,W,4);z=np.fromfile(paths["depth"],dtype="<f4").reshape(H,W)
 mask,sss,opacity=decode(b,d,z)
 if roi is not None:
  x0,y0,x1,y1=roi
  if not (0<=x0<x1<=W and 0<=y0<y1<=H):raise ValueError("baseline frozen ROI bounds")
  a=np.s_[y0:y1,x0:x1];mask=mask[a];sss=sss[a];opacity=opacity[a]
 return dict(frame=int(rows[0][0]),roi=roi,log_sha256=digest(log),plane_sha256={k:digest(p) for k,p in paths.items()},pixel_format="PF_B8G8R8A8 nonsrgb; PF_R32_FLOAT depth",**metric(mask,sss,opacity))
def main():
 ap=argparse.ArgumentParser();ap.add_argument("--profile",type=Path,required=True);ap.add_argument("--log",type=Path,required=True);ap.add_argument("--roi",nargs=4,type=int);a=ap.parse_args()
 print(json.dumps(real(a.profile,a.log,a.roi),indent=2))
if __name__=="__main__":main()
