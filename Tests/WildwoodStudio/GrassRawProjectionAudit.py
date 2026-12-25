"""Read the owner's authorized source glTF and report raw triangle projections.
No import, author, render, copy, save or Unreal launch. PBR textures omitted.
Actual UE bounds may be compared separately to ensure matching native scale."""
import argparse,hashlib,json,math
from pathlib import Path
import numpy as np
from PIL import Image,ImageDraw

def digest(raw):return hashlib.sha256(raw).hexdigest()
def audit(gltf):
    document=json.loads(gltf.read_bytes())
    assert len(document["buffers"])==1
    path=(gltf.parent/document["buffers"][0]["uri"]).resolve()
    assert path.parent==gltf.parent.resolve() and path.is_file()
    raw=path.read_bytes()
    def accessor(i):
        a=document["accessors"][i];v=document["bufferViews"][a["bufferView"]]
        assert v.get("buffer",0)==0 and "sparse" not in a
        dt={5126:"<f4",5125:"<u4",5123:"<u2",5121:"u1"}[a["componentType"]]
        n={"SCALAR":1,"VEC2":2,"VEC3":3}[a["type"]];off=v.get("byteOffset",0)+a.get("byteOffset",0)
        stride=v.get("byteStride",np.dtype(dt).itemsize*n)
        return np.ndarray((a["count"],n),dtype=dt,buffer=raw,offset=off,strides=(stride,np.dtype(dt).itemsize)).copy()
    def raster(points,tris):
        lo=points.min(0);hi=points.max(0);ratio=2048/max(hi-lo);xy=(points-lo)*ratio+1
        with Image.new("1",(int(math.ceil((hi[0]-lo[0])*ratio))+4,int(math.ceil((hi[1]-lo[1])*ratio))+4)) as im:
            draw=ImageDraw.Draw(im)
            for tri in tris:draw.polygon([tuple(q) for q in xy[tri]],fill=1)
            return np.count_nonzero(np.array(im))/(ratio*ratio)
    rows=[]
    for node in document["nodes"]:
        assert "matrix" not in node and "rotation" not in node and "scale" not in node
        assert len(document["meshes"][node["mesh"]]["primitives"])==1
        m=document["meshes"][node["mesh"]]["primitives"][0];assert m.get("mode",4)==4
        v=accessor(m["attributes"]["POSITION"]);t=accessor(m["indices"]).reshape(-1,3)
        assert np.isfinite(v).all() and int(t.max())<len(v)
        bb=v.max(0)-v.min(0);ellipse=math.pi/4*float(bb[0])*float(bb[2]);top=raster(v[:,[0,2]],t)
        sides=[]
        for az in (0,math.pi/4,math.pi/2):
            r=np.cos(az)*v[:,0]+np.sin(az)*v[:,2];dep=-np.sin(az)*v[:,0]+np.cos(az)*v[:,2]
            angle=math.pi/6;pt=np.stack([r,np.sin(angle)*dep+np.cos(angle)*v[:,1]],axis=1)
            sides.append(raster(pt,t))
        rows.append(dict(name=node["name"],width_m=float(bb[0]),depth_m=float(bb[2]),height_m=float(bb[1]),triangles=len(t),bbox_ellipse_m2=ellipse,top_triangle_union_m2=top,top_fraction_of_ellipse=top/ellipse,oblique_triangle_union_m2=sides))
    return dict(status="MEASURED_RAW_OPAQUE_TRIANGLE_PROJECTION_NOT_NATIVE_RENDER_OR_OPTICAL_COVER",gltf_sha256=digest(gltf.read_bytes()),bin_sha256=digest(raw),rows=rows,method="Native source glTF local mesh unscaled, Y-up, triangle union rasterized longest bound at 2048 px; no material, light or camera perspective; top horizontal union geometric bound, three 30deg elevation azimuth projections. This is not observed game optical cover.")
if __name__=="__main__":
    ap=argparse.ArgumentParser();ap.add_argument("--gltf",type=Path,required=True);ap.add_argument("--out",type=Path,required=True);a=ap.parse_args()
    data=audit(a.gltf.resolve())
    with a.out.open("x",encoding="utf8") as out:json.dump(data,out,indent=2)
