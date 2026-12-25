"""Exact original grass source topology: one private per-triangle blade ordinal.

Consumes an actual UE source-corner readback and previously verified bottom
root roster; never writes assets or proprietary corners into tracked source.
Weld tolerance is the same 0.0001 cm as the prior physical root extraction.
"""
import argparse
import hashlib
import json
import math
from collections import defaultdict
from pathlib import Path

WELD_CM = 0.0001
NAMES = ("SM_ShortGrass", "SM_ShortMidGrass")
ROOT_COUNT = (47, 48)
TRIANGLES = (12220, 12480)
def canonical(v):
    return json.dumps(v, sort_keys=True, separators=(",", ":"), allow_nan=False).encode()
def digest(v):
    return hashlib.sha256(canonical(v)).hexdigest()
def sha(p):
    with p.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()
def req(v, detail):
    if not v:
        raise RuntimeError(detail)
def key(p):
    req(len(p) == 3 and all(math.isfinite(x) for x in p), "finite source position")
    return tuple(round(x / WELD_CM) for x in p)
def partition(corners, root_positions):
    """Triangle-components via welded edges/vertices; exact root matching."""
    parent = list(range(len(corners)))
    def find(a):
        while parent[a] != a:
            parent[a] = parent[parent[a]]
            a = parent[a]
        return a
    def join(a,b):
        a,b=find(a),find(b)
        if a != b:
            parent[max(a,b)] = min(a,b)
    owners = {}
    for ordinal, tri in enumerate(corners):
        req(len(tri)==3,"triangle corner closure")
        for c in tri:
            p=key(c["p"])
            if p in owners:
                join(ordinal,owners[p])
            else:
                owners[p]=ordinal
    connected=defaultdict(list)
    for ordinal in range(len(corners)):
        connected[find(ordinal)].append(ordinal)
    # Stable actual original roster order, NOT component discovery order.
    # Root exact source bottom must be present: no nearest arbitrary vertex.
    by_root={key(p):i for i,p in enumerate(root_positions)}
    req(len(by_root)==len(root_positions)==len(connected),"one exact root per connected original blade")
    result=[None]*len(root_positions)
    ordinals=[-1]*len(corners)
    for chain in connected.values():
        ps=[tuple(c["p"]) for i in chain for c in corners[i]]
        bottom=min(ps,key=lambda p:(p[2],p[0],p[1]))
        candidates={by_root[key(p)] for p in ps if key(p) in by_root}
        req(len(candidates)==1,"unique original root identity in every blade")
        root=candidates.pop()
        req(result[root] is None and abs(root_positions[root][2]-bottom[2])<=WELD_CM,
            "original retained root is actual component bottom")
        result[root]={"blade":root,"root_cm":root_positions[root],"triangles":len(chain),
            "triangle_ordinals":chain,"corner_sha256":digest([corners[i] for i in chain])}
        for i in chain:
            req(ordinals[i]==-1,"triangle has only one blade owner")
            ordinals[i]=root
    req(all(v is not None for v in result) and all(v>=0 for v in ordinals),"complete source triangle ownership")
    return result,ordinals
def solve(raw,roots):
    req(raw["source_unchanged"] and roots["source_original_unchanged"],"actual unchanged original source")
    rows={x["package"].rsplit("/",1)[-1]:x for x in raw["rows"]}
    roster={x["package"].rsplit("/",1)[-1]:x for x in roots["sources"]}
    output=[]
    for name,nr,nt in zip(NAMES,ROOT_COUNT,TRIANGLES):
        row=rows[name];source=row["actual_source"];r=roster[name]
        req(row["native_nanite"] and not row["cpu_access"] and source["triangles"]==r["source_triangles"]==nt,"exact source geometry")
        req(row["material"]==r["material"] and r["root_count"]==nr,"exact source material and prior root roster")
        corners=source["corners"];req(len(corners)==nt and all(len(c["uv"])==1 for t in corners for c in t),"actual source UV0 exact")
        result,ordinal=partition(corners,r["physical_bottom_vertices_cm"])
        output.append({"package":row["package"],"material":row["material"],"triangles":nt,"roots":nr,
            "source_corner_sha256":digest(corners),"source_bounds_cm":[source["min_cm"],source["max_cm"]],
            "blade_partition":result,"triangle_to_blade":ordinal,"source_uv_channels":1,
            "ordinal_code":"exact integer 0..47; new separate UV channel only after complete graph audit"})
    return output
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--raw",type=Path,required=True);p.add_argument("--raw-sha",required=True)
    p.add_argument("--roots",type=Path,required=True);p.add_argument("--roots-sha",required=True)
    p.add_argument("--out",type=Path,required=True);a=p.parse_args()
    req(sha(a.raw)==a.raw_sha and sha(a.roots)==a.roots_sha,"exact input evidence")
    root=json.loads(a.roots.read_bytes());req(root["raw_sha256"]==a.raw_sha,"actual roster source provenance")
    rows=solve(json.loads(a.raw.read_bytes()),root)
    result={"status":"ACTUAL_SOURCE_BLADE_PARTITION_VERIFIED_PENDING_COMPLETE_NATIVE_ATTRIBUTES_WPO",
            "raw_sha256":a.raw_sha,"roots_sha256":a.roots_sha,"sources":rows,
            "source_assets_changed":False,"native_derivative_authority":False,"native_motion":False,"release_eligible":False}
    req(not a.out.exists(),"fresh isolated private output")
    with a.out.open("x",encoding="utf8") as f:json.dump(result,f,separators=(",",":"))
    print(json.dumps({"status":result["status"],"source_roots":[r["roots"] for r in rows],
                      "source_triangles":[r["triangles"] for r in rows],"out_sha256":sha(a.out)}))
if __name__=="__main__":
    main()
