"""Additive exact, private living-ground artist admission. Never package this trial."""
from pathlib import Path
import hashlib,json,re
BASE="002a28766da8cb875a6144054f5359fd85c38e5b30142c769339f4514925e11e"
ROOT="Content/Foundry/RuntimeFoliage/LivingGround/"
SOURCES={
 "/Game/Foundry/RuntimeFoliage/MI_LanternGrassOpaque":"Grass",
 "/Game/Foundry/Scans/Fern/fern_02_2k/Materials/fern_02":"Fern",
 "/Game/Foundry/Scans/Flower/dandelion_01_2k/Materials/dandelion_01":"Flower",
}
def sha(p):
 with p.open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def require(v,m):
 if not v:raise RuntimeError(m)
def inspect(stage,base_rows,base):
 require(base==BASE,"Exact prior V8 SM5 preview required")
 stage=Path(stage).resolve()
 def load(name):
  p=(stage/"Saved"/name).resolve();require(p.is_relative_to(stage/"Saved"),"Private proof escaped stage")
  return json.loads(p.read_text(encoding="utf8")),sha(p)
 author,ah=load("LivingGroundAuthor.json");fresh,fh=load("LivingGroundFresh.json")
 require(author["source_receipt"]==base and fresh["author_sha256"]==ah,"Source/artist proof mismatch")
 a={r["source"]:r for r in author["rows"]};b={r["source"]:r for r in fresh["rows"]}
 require(set(a)==set(b)==set(SOURCES),"Three source growth roles required")
 base_names={r["package"] for r in base_rows};rows=author["files"];names={r["package"] for r in rows}
 def package(path):return "Content/"+path.removeprefix("/Game/").split(".")[0]+".uasset"
 for src,name in SOURCES.items():
  row=a[src];view=b[src];expected="/Game/Foundry/RuntimeFoliage/LivingGround/MI_Living"+name
  require(package(src) in base_names and row["derived"]==view["derived"]==expected+"."+expected.split("/")[-1],"Source/derived path mismatch")
  require(package(view["derived"]) in names and package(row["derived_master"]) in names,"Missing derived graph closure")
  require(row["effective_source_surface_preserved"] is True and row["wind_bound_cm"]==45. and view["actual_connected_wind"] is True and view["actual_connected_color"] is True and view["source_texture_parameters_preserved"] is True,"Fresh source PBR/motion proof missing")
 require(ROOT+"MPC_LivingGroundWind.uasset" in names and len(rows)==len(names) and 7<=len(rows)<=16,"Unexpected living-ground closure")
 for row in rows:
  n=row["package"];require(re.fullmatch(ROOT+r"(?:MPC_LivingGroundWind|M_Living(?:Grass|Fern|Flower)|MI_Living(?:Grass|Fern|Flower)(?:_Parent\d+)?)\.uasset",n) is not None,"Invalid derived package")
  f=(stage/n).resolve();require(f.is_relative_to(stage/"Content"/"Foundry"/"RuntimeFoliage"/"LivingGround") and f.is_file() and f.stat().st_size==row["bytes"] and sha(f)==row["sha256"],"Derived package size/hash mismatch")
 return {"author_sha256":ah,"fresh_sha256":fh,"assets":len(rows),"bytes":sum(r["bytes"] for r in rows)},rows
def augment(stage,base_rows,base,ticket):
 if not ticket:return base_rows
 actual,rows=inspect(stage,base_rows,base);require(actual==ticket,"Changed living-ground derived proof")
 return base_rows+rows
