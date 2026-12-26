"""Prepare deterministic geometry-derived atlas layout only, from owner verified native UV0 exports.
No Unreal launch, no texture processing, no licensed asset publication. The actual PBR/alpha
bake requires a separate isolated native source graph and appearance review.
"""
from pathlib import Path
import argparse,csv,hashlib,json,math,random
PINS={
  "source-5.tsv":("344a3693bdd5a384c020f1c31b10b61e539520f4dc57e3c342abd412d27ba8d9",37,4144),
  "source-6.tsv":("4eee82aa5b223c34bf9f5cf959939d59ac45e0fdf0a6c0e1ee98fd7f1de8d2d2",31,3472),
  "source-7.tsv":("7cb0b495175e4313fb358053676f0edcb998c6521bac2ebe618caf07a0a7bc1e",29,3248),
}
MESH_SCALE=.48
PERIOD_M=.28
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def source_components(folder):
    shapes=[]
    for filename,(pin,count,triangles) in PINS.items():
        path=folder/filename;assert sha(path)==pin
        with path.open(newline="") as f:raw=list(csv.DictReader(f,delimiter="\t"))
        assert len(raw)==triangles*3
        links={}
        def find(x):
            links.setdefault(x,x)
            while links[x]!=x:
                links[x]=links[links[x]];x=links[x]
            return x
        def unite(a,b):links[find(a)]=find(b)
        faces=[]
        for i in range(0,len(raw),3):
            rows=raw[i:i+3];assert all(int(r["triangle"])==i//3 and int(r["corner"])==j for j,r in enumerate(rows))
            vs=[int(r["vertex"]) for r in rows];unite(vs[0],vs[1]);unite(vs[0],vs[2]);faces.append((vs,rows))
        groups={}
        for vs,rows in faces:groups.setdefault(find(vs[0]),[]).append(rows)
        assert len(groups)==count
        for part in groups.values():
            assert len(part)==112
            all_rows=[r for tri in part for r in tri]
            bounds=[[min(float(r[k]) for r in all_rows),max(float(r[k]) for r in all_rows)] for k in ("x_cm","y_cm","z_cm")]
            centre=[sum(b)*.5 for b in bounds[:2]]
            # Use original UV0 and true vertices, never fabricate a pink circle.
            face_ids=[int(tri[0]["triangle"]) for tri in part]
            area=0.
            for tri in part:
                a,b,c=[(float(v["x_cm"])*MESH_SCALE*.01,float(v["y_cm"])*MESH_SCALE*.01) for v in tri]
                area+=abs((b[0]-a[0])*(c[1]-a[1])-(b[1]-a[1])*(c[0]-a[0]))*.5
            assert area>0.
            shapes.append(dict(source=filename,triangle_ids=face_ids,centre_cm=centre,base_cm=bounds[2][0],bbox_xy_cm=[bounds[0][1]-bounds[0][0],bounds[1][1]-bounds[1][0]],triangle_projection_sum_m2=area))
    assert len(shapes)==97
    return shapes
def layout(shapes,seed):
    rng=random.Random(seed);placements=[]
    for y in range(28):
        for x in range(28):
            shape=rng.randrange(len(shapes))
            px=((x+.5+(.23 if y%2 else -.23))*.01+rng.uniform(-.0018,.0018))%PERIOD_M
            py=((y+.5)*.01+rng.uniform(-.0018,.0018))%PERIOD_M
            # Exact dimensions; periodic copies at boundaries are the same
            # source pose, not extra stock. Bake top surface through origin UV.
            placements.append(dict(shape=shape,x_m=px,y_m=py,yaw_rad=rng.random()*2*math.pi,uniform_source_scale=MESH_SCALE,material_layer_order=rng.randrange(8)))
    return dict(seed=seed,period_m=PERIOD_M,placements=placements,raw_triangle_projection_sum_m2=sum(shapes[p["shape"]]["triangle_projection_sum_m2"] for p in placements),optical_mask_coverage=None)
def geometry_coverage(folder,shapes,layout_data):
    # Numeric source silhouette projection only, NOT alpha or PBR raster.
    # 0.25mm diagnostic approximation; no image or asset is written.
    from PIL import Image,ImageDraw
    pitch=.00025;side=round(PERIOD_M/pitch)
    image=Image.new("1",(side,side),0);draw=ImageDraw.Draw(image)
    faces={}
    for filename in PINS:
        with (folder/filename).open(newline="") as f:rows=list(csv.DictReader(f,delimiter="\t"))
        faces[filename]=[(tuple((float(r["x_cm"]),float(r["y_cm"])) for r in rows[i:i+3])) for i in range(0,len(rows),3)]
    for item in layout_data["placements"]:
        shape=shapes[item["shape"]];ox,oy=shape["centre_cm"]
        co,si=math.cos(item["yaw_rad"]),math.sin(item["yaw_rad"])
        for idx in shape["triangle_ids"]:
            tri=[]
            for x,y in faces[shape["source"]][idx]:
                u=(x-ox)*MESH_SCALE*.01;v=(y-oy)*MESH_SCALE*.01
                tri.append((item["x_m"]+co*u-si*v,item["y_m"]+si*u+co*v))
            x0=min(q[0] for q in tri);x1=max(q[0] for q in tri);y0=min(q[1] for q in tri);y1=max(q[1] for q in tri)
            dx=[0.]+([PERIOD_M] if x0<0. else [])+([-PERIOD_M] if x1>=PERIOD_M else [])
            dy=[0.]+([PERIOD_M] if y0<0. else [])+([-PERIOD_M] if y1>=PERIOD_M else [])
            for a in dx:
                for b in dy:draw.polygon([(round((x+a)/pitch),round((y+b)/pitch)) for x,y in tri],fill=255)
    return image.histogram()[255]/(side*side)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--source-folder",type=Path,required=True);p.add_argument("--private-plan",type=Path);p.add_argument("--geometry-only-coverage",action="store_true");a=p.parse_args()
    shapes=source_components(a.source_folder);layers=[layout(shapes,0xC412A7+i) for i in range(3)]
    if a.geometry_only_coverage:
        for layer in layers:layer["geometry_projection_union_fraction_approx"]=geometry_coverage(a.source_folder,shapes,layer)
    result=dict(status="ACTUAL_NATIVE_GEOMETRY_LAYOUT_PENDING_NATIVE_PBR_BAKE",source_pins=PINS,source_scale=MESH_SCALE,component_shapes=shapes,layouts=layers,actual_alpha_coverage=None,biological_stock=False,rendered=False,release=False)
    if a.private_plan:
        if a.private_plan.exists():raise FileExistsError(a.private_plan)
        with a.private_plan.open("x",encoding="utf8") as f:json.dump(result,f,indent=2)
    print(json.dumps(dict(status=result["status"],shape_count=len(shapes),layouts=[{"seed":x["seed"],"placements":len(x["placements"]),"raw_triangle_projection_sum_m2":x["raw_triangle_projection_sum_m2"],"geometry_projection_union_fraction_approx":x.get("geometry_projection_union_fraction_approx")} for x in layers],native=False,rendered=False)))
if __name__=="__main__":main()
