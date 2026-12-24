"""Exact, additive RT-only source-assembly diagnostic. No release authority."""
from pathlib import Path
import hashlib,json,re
BASE="865dead3ec846b692ea805510d7ea131fa294e75fc11a71ce1b8c69ec3c9e756"
ROOT="Content/Foundry/LanternRTProxy/"
ROOTS={"Tree_Norway_Spruce_01_A":2003,"Tree_Norway_Spruce_01_B":2673,
       "Tree_Norway_Spruce_01_C":906,"Tree_European_Aspen_01_D":130}
def sha(p):
    with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def require(condition,message):
    if not condition:raise RuntimeError(message)
def inspect(stage,base_rows,base):
    require(base==BASE,"Exact corrected base material receipt required")
    stage=Path(stage).resolve()
    def load(name):
        p=(stage/"Saved"/name).resolve()
        require(p.is_relative_to(stage/"Saved"),"Proxy evidence path escaped stage")
        return json.loads(p.read_text(encoding="utf8")),sha(p)
    author,ah=load("ExactAssemblyAuthor.json");fresh,fh=load("ExactAssemblyFresh.json")
    native,nh=load("NativeAssemblyReadback.json")
    probe,ph=load("ExactMeshProbe.json");root_source={r["path"]:r["copies"][1] for r in probe["rows"]}
    require(author["source_receipt"]==base and author["native_sha256"]==nh and author["source_probe_sha256"]==ph and fresh["author_sha256"]==ah,"Proxy evidence identity mismatch")
    sources={v["source"]:v for v in author["rows"]};views={v["asset"]:v for v in fresh["rows"]}
    require(len(sources)==len(views)==len(native)==33 and set(sources)==set(native),"Proxy asset coverage mismatch")
    base_names={r["package"] for r in base_rows}
    def package(path):return "Content/"+path.removeprefix("/Game/").split(".")[0]+".uasset"
    root_nodes={}
    for src,row in sources.items():
        original=src.rsplit(".",1)[-1];path="/Game/Foundry/LanternRTProxy/SM_RT_"+original
        v=views.get(path,{})
        require(src.startswith("/Game/Megaplant_Library/") and package(src) in base_names and row["asset"]==path,"Unattested source/target")
        nodes=len(native[src]["nodes"]);parts=len(native[src]["parts"])
        require(row["nodes"]==nodes and row["parts"]==parts and all("translation" in n for n in native[src]["nodes"]),"Incomplete native assembly transform proof")
        if nodes:
            require(row.get("source_model_base") is True and row["triangles"]==root_source[src.split(".")[0]]["triangles"],"Proxy root must be exact raw source base, not collapsed assembly fallback")
            root_nodes[original]=nodes
        require(v.get("nodes")==nodes and v.get("source_triangles")==v.get("actual_triangles")==row["triangles"]>0 and v.get("histogram")==row["histogram"] and sum(row["histogram"].values())==row["triangles"],"Proxy geometry/material proof mismatch")
    require(root_nodes==ROOTS,"Whole mature-assembly coverage required")
    rows=author["files"];names={r["package"] for r in rows}
    require(len(rows)==len(names) and set(package(v["asset"]) for v in sources.values())<=names and 33<=len(rows)<=38,"Unexpected asset closure")
    for row in rows:
        name=row["package"];require(re.fullmatch(ROOT+r"(?:SM_RT_|MI_RT_)[A-Za-z0-9_]+\.uasset",name) is not None,"Invalid proxy package")
        p=(stage/name).resolve();require(p.is_relative_to(stage/"Content"/"Foundry"/"LanternRTProxy") and p.is_file() and p.stat().st_size==row["bytes"] and sha(p)==row["sha256"],"Proxy package hash/size mismatch")
    require(all(package(m) in base_names|names for v in sources.values() for m in v["materials"]),"Unattested proxy material closure")
    return {"author_sha256":ah,"fresh_sha256":fh,"native_sha256":nh,"assets":len(rows),"nodes":sum(root_nodes.values()),"bytes":sum(r["bytes"] for r in rows)},rows
def augment(stage,rows,base,ticket):
    if not ticket:return rows
    actual,extra=inspect(stage,rows,base)
    require(actual==ticket,"Proxy diagnostic receipt changed")
    return rows+extra
