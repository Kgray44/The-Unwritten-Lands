"""Partition exact native-source Bermuda blade ownership, never rescale.

Reads the previously native-qualified private candidate/sidecar bytes. Emits a
geometry provenance/fit planning manifest only, not a new mesh or native asset.
All original faces, UV0/normal references, root ordinals and blade geometry
remain intact; the proposed future asset operation is translation by cell center.
"""
import collections
import csv
import hashlib
import json
import math
import sys
from pathlib import Path

OBJ_SHA="ae7ed63d565b91bccc06815d5b4115e5b3182477ce4ca476cada48e8b70bcb69"
ATTR_SHA="52dceea6d5fbf231c96c5c4ac446757e1e880020f6543d89c286fc044d8a8238"
REPORT_SHA="fe07326e0b115009d01d1c51b21bd947cee8dd7b01f1f8563608a460fb395b56"
ROOTS=762
TRIANGLES=9995


def req(ok,msg):
    if not ok: raise ValueError(msg)


def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()


def exact(directory):
    obj=directory/"BermudaPatch_candidate.obj";attrs=directory/"BermudaPatch_root_attributes.csv";report=directory/"report.json"
    req((sha(obj),sha(attrs),sha(report))==(OBJ_SHA,ATTR_SHA,REPORT_SHA),"exact actual source provenance changed")
    vertices=[];faces=[];uv=0;normals=0
    for line in obj.read_text(encoding="utf-8").splitlines():
        if line.startswith("v "): vertices.append(tuple(map(float,line.split()[1:])))
        elif line.startswith("vt "): uv+=1
        elif line.startswith("vn "): normals+=1
        elif line.startswith("f "):
            refs=[tuple(map(int,v.split("/"))) for v in line.split()[1:]]
            req(len(refs)==3 and all(len(v)==3 for v in refs),"actual complete triangle corners")
            faces.append((refs,line))
    req(len(vertices)==10336 and len(faces)==TRIANGLES,"exact source geometry totals")
    roots={};vertex_ordinals=[];bottom={}
    with attrs.open(newline="") as stream:
        for row in csv.DictReader(stream):
            i=int(row["obj_vertex_zero_based"]);ordinal=int(row["root_ordinal"])
            xy=(float(row["root_local_x_m"]),float(row["root_local_y_m"]));h=float(row["height_from_root_m"])
            req(i==len(vertex_ordinals) and 0<=ordinal<ROOTS and all(abs(a)<=.25 for a in xy) and abs(vertices[i][2]-h)<1.e-8 and abs(float(row["root_ordinal_normalized"])-(ordinal+.5)/ROOTS)<2.e-7,"exact root/vertex sidecar")
            req(ordinal not in roots or roots[ordinal]==xy,"root coordinates changed")
            roots[ordinal]=xy;vertex_ordinals.append(ordinal)
            if h==0.:
                req(ordinal not in bottom,"duplicate actual zero height vertex")
                bottom[ordinal]=vertices[i][:2]
    req(len(vertex_ordinals)==len(vertices) and set(roots)==set(bottom)==set(range(ROOTS)),"complete original root/bottom ownership")
    root_faces=[]
    for refs,line in faces:
        req(all(0<v<=len(vertices) and 0<t<=uv and 0<n<=normals for v,t,n in refs),"source corner UV/normal index invalid")
        ids={vertex_ordinals[v-1] for v,_,_ in refs}
        req(len(ids)==1,"triangle crosses root blade ownership")
        root_faces.append((next(iter(ids)),line))
    return vertices,vertex_ordinals,roots,bottom,root_faces


def partition(source, divisions):
    vertices,owner,roots,bottom,faces=source
    req(divisions in (2,3,4),"reviewed subdivision choices")
    span=.50/divisions;cells=collections.defaultdict(list)
    for ordinal,(x,y) in roots.items():
        i=min(divisions-1,max(0,math.floor((x+.25)/span)));j=min(divisions-1,max(0,math.floor((y+.25)/span)))
        cells[i,j].append(ordinal)
    parts=[]
    for (i,j),ids in sorted(cells.items()):
        center=(-.25+(i+.5)*span,-.25+(j+.5)*span);ids=sorted(ids);owned=set(ids)
        vi=[k for k,o in enumerate(owner) if o in owned];fi=[k for k,(o,_) in enumerate(faces) if o in owned]
        # Future native UE recenter Y reflection is a translation only.
        local=[(vertices[k][0]-center[0],-(vertices[k][1]-center[1]),vertices[k][2]) for k in vi]
        radius=max(math.hypot(x,y) for x,y,z in local)
        root_rows=[]
        for ordinal in ids:
            x,y=roots[ordinal];bx,by=bottom[ordinal]
            root_rows.append({"original_ordinal":ordinal,"ordinal_uv":(ordinal+.5)/ROOTS,"root_xy_m":[x-center[0],-(y-center[1])],"bottom_xy_m":[bx-center[0],-(by-center[1])]})
        req(radius<.395 and all(math.dist(r["root_xy_m"],r["bottom_xy_m"])<=.028251 for r in root_rows),"native geometry/heel envelope")
        parts.append({"cell":[i,j],"source_center_m":list(center),"native_ue_translation_m":[center[0],-center[1]],"native_static_radius_m":radius,"clearance_radius_m":math.ceil(radius*1000.)/1000.+.002,"root_square_m":span,"source_vertices":len(vi),"source_triangles":len(fi),"source_roots":len(ids),"source_face_index_sha256":hashlib.sha256(",".join(map(str,fi)).encode()).hexdigest(),"source_face_reference_sha256":hashlib.sha256(("\n".join(faces[k][1] for k in fi)).encode()).hexdigest(),"root_rows":root_rows})
    req(len(parts)==divisions**2 and sum(p["source_vertices"] for p in parts)==len(vertices) and sum(p["source_triangles"] for p in parts)==TRIANGLES and sum(p["source_roots"] for p in parts)==ROOTS,"complete disjoint native ownership")
    req(len({r["original_ordinal"] for p in parts for r in p["root_rows"]})==ROOTS,"root ordinal duplication")
    return parts


def manifest(directory):
    source=exact(directory)
    proposals={str(div):partition(source,div) for div in (2,3,4)}
    return {"status":"ACTUAL_PRIVATE_SOURCE_GEOMETRY_PARTITION_PENDING_NATIVE_AUTHOR","source_obj_sha256":OBJ_SHA,"source_sidecar_sha256":ATTR_SHA,"source_report_sha256":REPORT_SHA,"source_triangles":TRIANGLES,"source_roots":ROOTS,"native_scale":1.,"all_original_triangle_uv0_normal_corner_indices_preserved":True,"all_root_ordinals_preserved_original_762_denominator":True,"no_native_asset_authored":True,"no_render_or_optical_density_claim":True,"reviewed_first_candidate_divisions":2,"original_clearance_radius_m":.395,"proposals":proposals}


if __name__=="__main__":
    directory,out=map(Path,sys.argv[1:3]);req(not out.exists(),"fresh private manifest path required");out.write_text(json.dumps(manifest(directory),indent=2),encoding="utf-8")
