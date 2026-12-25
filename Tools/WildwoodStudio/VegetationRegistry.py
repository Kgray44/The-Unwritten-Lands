"""Private receipt ledger and ecological roster handoff. No game or asset writes."""
from __future__ import annotations
import argparse,hashlib,json,math,re,sys
from pathlib import Path
from collections import Counter

STAGES=("owned","downloaded","imported","reopened","integrated","rendered","qualified","preview")
LAYERS={
"A":("emergent",("tree",)),"B":("mature-canopy",("tree",)),"C":("secondary-canopy",("tree",)),
"D":("saplings-understory",("sapling","shrub")),"E":("herbaceous",("fern","grass","flower","berry","nettle","forb","emergent-herb")),
"F":("ground-cover",("moss","litter","needle","soil","grass")),"G":("physical-features",("stick","log","root","stone","stump")),
"H":("atmospheric-detail",("leaf","pollen","seed","moisture","wildlife"))}
ROLE_LAYER={"Spruce":("A","B","C"),"Aspen":("A","B","C"),"SpruceYoung":("C","D"),"AspenYoung":("C","D"),"AlderYoung":("D",),
"ShrubMiddle":("D",),"ShrubFringe":("D",),"Fern":("E",),"Grass":("E","F"),"Flower":("E",),"Nettle":("E",),"Moss":("F",),
"LivingMoss":("F",),"GroundTuft":("E","F"),"GroundCelandine":("E",),"GroundBranch":("G",),"Stone":("G",),"Root":("G",),
"Deadwood":("G",),"Stump":("G",),"Cliff":("G",),"ScanDeadfall":("G",),"ScanRoot":("G",)}
FAMILIES=("conifer","hardwood","pioneer","wetwood")
MOTION=("skeletal_branch","rooted_wpo","static_physical","material_surface","airborne_owner","wildlife_owner")
RANGES={"elevation_m":(-10000,10000),"slope":(0,10),"aspect_deg":(0,360),"temperature_c":(-100,100),"soil_moisture":(0,1),
"soil_organic":(0,1),"soil_mineral":(0,1),"wetness":(0,1),"rainfall":(0,10),"water_distance_m":(0,100000),
"sunlight":(0,1),"canopy":(0,1),"wind_shelter":(0,1),"competition":(0,1),"disturbance":(0,1),"decomposition":(0,1),"age":(0,1),"succession":(0,1)}
HEX=re.compile(r"[0-9a-f]{64}");ID=re.compile(r"[a-z0-9][a-z0-9-]{0,63}")
UUID=re.compile(r"[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}")
class RegistryError(ValueError):pass
def need(ok,msg):
    if not ok:raise RegistryError(msg)
def exact(v,keys,msg):need(isinstance(v,dict) and set(v)==set(keys),msg)
def text(v,msg):need(isinstance(v,str) and 0<len(v)<=200 and not any(ord(c)<32 for c in v),msg)
def number(v,lo,hi,msg):need(type(v) in (int,float) and math.isfinite(v) and lo<=v<=hi,msg)
def seal(p):
    with Path(p).open("rb") as f:return hashlib.file_digest(f,"sha256").hexdigest()
def digest(v):return hashlib.sha256(json.dumps(v,sort_keys=True,separators=(",",":"),ensure_ascii=True).encode()).hexdigest()
def safe(root,rel):
    need(isinstance(rel,str) and chr(92) not in rel and ":" not in rel,"relative portable path")
    q=Path(rel);need(not q.is_absolute() and ".." not in q.parts and q.parts,"unsafe path")
    p=root/q;need(p.is_file() and p.resolve().is_relative_to(root.resolve()) and not p.is_symlink(),"missing or outside evidence");return p
def files(root,rows,package=False):
    need(isinstance(rows,list) and rows,"nonempty file seals")
    seen=set()
    for v in rows:
        exact(v,("path","sha256","bytes"),"file seal");q=safe(root,v["path"])
        need(v["path"] not in seen and type(v["bytes"]) is int and v["bytes"]>0 and isinstance(v["sha256"],str) and HEX.fullmatch(v["sha256"]),"file identity")
        seen.add(v["path"]);need(q.stat().st_size==v["bytes"] and seal(q)==v["sha256"],"file bytes disagree")
        if package:need(v["path"].startswith("Content/") and q.suffix in (".uasset",".uexp",".ubulk"),"native project package only")
def proposal(v):
    exact(v,("layer","kind","family","species","role","habitat","motion"),"explicit ecological proposal")
    layer=v["layer"];need(layer in LAYERS and v["kind"] in LAYERS[layer][1],"distinct ecological layer")
    text(v["species"],"species label");need(v["family"] is None or v["family"] in FAMILIES,"functional family")
    need(v["motion"] in MOTION,"motion ownership proposal")
    if v["role"] is not None:need(v["role"] in ROLE_LAYER and layer in ROLE_LAYER[v["role"]],"incompatible owner role")
    if layer in "ABC":need(v["family"] in FAMILIES and v["motion"]=="skeletal_branch","canopy needs family and branch motion")
    need(isinstance(v["habitat"],dict) and set(v["habitat"])<=set(RANGES),"habitat conditions")
    for k,interval in v["habitat"].items():
        need(isinstance(interval,list) and len(interval)==2,"habitat interval")
        lo,hi=RANGES[k];number(interval[0],lo,hi,k);number(interval[1],lo,hi,k);need(interval[0]<=interval[1],k)
    return v
def measured(v):
    exact(v,("native_kind","bounds_m","root_m","bone_count","material_slots","packages"),"actual native measurements")
    need(v["native_kind"] in ("skeletal","static","material","effect","actor"),"native representation")
    if v["native_kind"] in ("skeletal","static"):
        need(isinstance(v["bounds_m"],list) and isinstance(v["root_m"],list) and len(v["bounds_m"])==len(v["root_m"])==3,"native dimensions/root")
        for x in v["bounds_m"]:number(x,.000001,500,"native size")
        for x in v["root_m"]:number(x,-500,500,"native root")
        need(type(v["bone_count"]) is int and 0<=v["bone_count"]<=100000 and (v["bone_count"]>0)==(v["native_kind"]=="skeletal"),"native skeleton")
        need(type(v["material_slots"]) is int and 0<=v["material_slots"]<=128,"native material slots")
    else:
        need(all(v[k] is None for k in ("bounds_m","root_m","bone_count","material_slots")),"non-mesh measures are not applicable; leave null")
def staged(chain):return [x for x in chain if x["stage"]!="proposal"]
def authored(chain):
    for x in reversed(chain):
        if x["stage"]=="proposal":return x["data"]
    return chain[0]["data"]["proposal"]
def snapshot(events,evidence_root,package_root):
    need(isinstance(events,list),"event array");chains={};last_hash="0"*64
    for ev in events:
        exact(ev,("asset_id","stage","previous","evidence","data","event_sha256"),"event schema")
        key=ev["asset_id"];need(isinstance(key,str) and ID.fullmatch(key),"stable asset variant id")
        need(ev["previous"]==last_hash and digest({k:v for k,v in ev.items() if k!="event_sha256"})==ev["event_sha256"],"append order/bytes changed")
        last_hash=ev["event_sha256"];all_events=chains.setdefault(key,[]);chain=staged(all_events)
        if ev["stage"]=="proposal":
            need(1<=len(chain)<=4,"proposal only after owned and before integration")
            files(evidence_root,ev["evidence"]);proposal(ev["data"]);all_events.append(ev);continue
        need(len(chain)<len(STAGES) and ev["stage"]==STAGES[len(chain)],"stage missing/out of order")
        files(evidence_root,ev["evidence"]);d=ev["data"];stage=ev["stage"]
        proof_paths={v["path"] for v in ev["evidence"]}
        def proof(name):need(isinstance(name,str) and name in proof_paths,"proof must be exactly sealed receipt path")
        if stage=="owned":
            exact(d,("fab_listing_id","display_name","variant","proposal"),"owned library record")
            need(isinstance(d["fab_listing_id"],str) and UUID.fullmatch(d["fab_listing_id"]),"exact Fab listing UUID")
            text(d["display_name"],"display name");text(d["variant"],"variant")
            if d["proposal"] is not None:proposal(d["proposal"])
            need(not any(x and x[0]["data"]["fab_listing_id"]==d["fab_listing_id"] and x[0]["data"]["variant"]==d["variant"] for k,x in chains.items() if k!=key),"duplicate listing variant")
        elif stage=="downloaded":
            exact(d,("download_files",),"download record");files(evidence_root,d["download_files"])
        elif stage in ("imported","reopened"):
            measured(d);files(package_root,d["packages"],True)
            if stage=="reopened":need(d==chain[-1]["data"],"independent reopen differs; new variant required")
        elif stage=="integrated":
            exact(d,("source_commit","population_id","role","native_package","placement_witness"),"integration readback")
            need(isinstance(d["source_commit"],str) and re.fullmatch(r"[0-9a-f]{40}",d["source_commit"]),"actual source commit")
            text(d["population_id"],"independent population id");proof(d["placement_witness"])
            pr=authored(all_events);need(pr is not None and pr["role"] is not None and d["role"]==pr["role"] and bool(pr["habitat"]),"unbound ecological proposal")
            need(d["native_package"] in {x["path"] for x in chain[3]["data"]["packages"]},"not independently reopened package")
            if pr["motion"]=="skeletal_branch":need(chain[3]["data"]["native_kind"]=="skeletal","native skeletal canopy required")
        elif stage=="rendered":
            exact(d,("source_commit","capture_set","native_exit","visible_layers","motion_witness"),"render readback")
            need(d["source_commit"]==chain[4]["data"]["source_commit"] and type(d["native_exit"]) is int and d["native_exit"]==0,"same-source native terminal")
            proof(d["capture_set"]);need(isinstance(d["visible_layers"],list) and set(d["visible_layers"])<=set(LAYERS) and len(set(d["visible_layers"]))==len(d["visible_layers"]),"observed layers")
            need(authored(all_events)["layer"] in d["visible_layers"],"candidate not visible")
            if d["motion_witness"] is not None:proof(d["motion_witness"])
        elif stage=="qualified":
            exact(d,("source_commit","technical_review","visual_review","motion_review","performance_review","physical_review"),"qualification")
            need(d["source_commit"]==chain[4]["data"]["source_commit"],"same-source review")
            for k in ("technical_review","visual_review","performance_review","physical_review"):proof(d[k])
            if authored(all_events)["motion"] in ("skeletal_branch","rooted_wpo","airborne_owner","wildlife_owner"):
                need(chain[-1]["data"]["motion_witness"] is not None,"actual movement not observed");proof(d["motion_review"])
            else:need(d["motion_review"] is None,"nonmoving role cannot claim motion")
        elif stage=="preview":
            exact(d,("source_commit","private_profile","owner_approval","native_route_receipt"),"preview admission")
            need(d["source_commit"]==chain[4]["data"]["source_commit"],"same-source preview")
            text(d["private_profile"],"private profile");proof(d["owner_approval"]);proof(d["native_route_receipt"])
        all_events.append(ev)
    return chains
def append(events,asset_id,stage,evidence,data,evidence_root,package_root):
    ev=dict(asset_id=asset_id,stage=stage,evidence=evidence,data=data,previous=events[-1]["event_sha256"] if events else "0"*64)
    ev["event_sha256"]=digest(ev);out=events+[ev];snapshot(out,evidence_root,package_root);return out
def roster(chains):
    result=[]
    for id,events in sorted(chains.items()):
        c=staged(events);pr=authored(events);row=dict(asset_id=id,stage=c[-1]["stage"],proposal=pr,listing_id=c[0]["data"]["fab_listing_id"],
            provenance_event=events[-1]["event_sha256"],native=None,integration_candidate=False,qualified=len(c)>=7,preview=len(c)>=8)
        if len(c)>=4:
            row["native"]=c[3]["data"]
            row["integration_candidate"]=bool(pr is not None and pr["role"] and pr["habitat"] and (pr["motion"]!="skeletal_branch" or row["native"]["native_kind"]=="skeletal"))
        result.append(row)
    return dict(schema=1,automatic_population=False,ordinary_default=False,release_authority=False,assets=result)
def habitat_support(row,site):
    """Eligibility against existing owner's physical readback, not placement."""
    pr=row["proposal"]
    if not row["integration_candidate"] or pr is None or not pr["habitat"]:return False
    for k,(lo,hi) in pr["habitat"].items():
        if k not in site:return False
        v=site[k]
        if type(v) not in (int,float) or not math.isfinite(v) or not lo<=v<=hi:return False
    if pr["layer"] in "ABCDEFG" and site.get("dry_contact") is not True:return False
    return True
def visible_structure(rows):
    """Measured union masks only; no tree counts or inferred missing layers."""
    result={}
    for row in rows:
        exact(row,("view_id","layer","visible_fraction","species","distance_band","sightline_m"),"visibility observation")
        text(row["view_id"],"view id");need(row["layer"] in LAYERS,"layer")
        number(row["visible_fraction"],0,1,"union visible raster fraction");number(row["sightline_m"],0,10000,"sightline")
        need(row["distance_band"] in ("0-5","5-20","20-60","60-200","200-1000","1000+"),"distance band")
        need(isinstance(row["species"],list) and len(set(row["species"]))==len(row["species"]),"unique observed species")
        for name in row["species"]:text(name,"observed species")
        key=(row["view_id"],row["layer"],row["distance_band"]);need(key not in result,"one union per view and layer/range");result[key]=row
    return list(result.values())
def read_json(p):return json.loads(p.read_bytes())
def write_new(p,v):
    with p.open("x",encoding="utf-8",newline="\n") as f:json.dump(v,f,indent=2,sort_keys=True);f.write("\n")
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--evidence-root",required=True,type=Path);p.add_argument("--project-root",required=True,type=Path)
    sub=p.add_subparsers(dest="command",required=True)
    for k in ("validate","roster","append"):
        x=sub.add_parser(k);x.add_argument("ledger",type=Path)
        if k!="validate":x.add_argument("out",type=Path)
        if k=="append":x.add_argument("event",type=Path)
    a=p.parse_args()
    try:
        events=read_json(a.ledger)
        if a.command=="append":
            v=read_json(a.event);exact(v,("asset_id","stage","evidence","data"),"append event");write_new(a.out,append(events,**v,evidence_root=a.evidence_root,package_root=a.project_root))
        else:
            chains=snapshot(events,a.evidence_root,a.project_root)
            if a.command=="roster":write_new(a.out,roster(chains))
            else:print(json.dumps(dict(assets=len(chains),stages=dict(Counter(staged(c)[-1]["stage"] for c in chains.values())))))
    except (RegistryError,OSError,ValueError,TypeError,KeyError) as exc:print(str(exc),file=sys.stderr);return 1
    return 0
if __name__=="__main__":raise SystemExit(main())
