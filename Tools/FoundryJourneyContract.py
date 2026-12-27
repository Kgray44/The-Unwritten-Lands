"""F10 portable observation contract, not a native Foundry case.

The actual continuous journey owner is not yet connected to these hooks.
This checker cannot certify a game run, player input, process restart, or
release from user-supplied JSON. It checks only the portable identity,
custody, conservation and recovery relationships of an observation record.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import sys

CASE = "Foundry.WetTwigJourney.v1"
STEPS = ("gather","store_select","craft","carry","place","save","write_exit","resume")
MAX = 65536
U64 = (1 << 64) - 1
SHA40 = re.compile(r"[a-f0-9]{40}")
SHA64 = re.compile(r"[a-f0-9]{64}")
PAIR = re.compile(r"[a-f0-9]{32}")


def require(ok, why):
    if not ok:
        raise ValueError(why)


def exact(data,keys,where):
    require(type(data) is dict and set(data)==set(keys.split()),"Exact "+where+" schema")


def uint(v,name,zero=False):
    require(type(v) is int and (0 if zero else 1)<=v<=U64,"Invalid "+name)
    return v


def ref(v,name):
    require(type(v) is list and len(v)==2,"Exact item/history reference: "+name)
    return (uint(v[0],name+" item"),uint(v[1],name+" history"))


def refs(v,name,maximum=256):
    require(type(v)is list and len(v)<=maximum,"Bounded exact refs: "+name)
    rows=[ref(x,name)for x in v]
    require(len({x[0]for x in rows})==len(rows)and len({x[1]for x in rows})==len(rows),
            "Duplicate item or history: "+name)
    return rows


def token(v,name,pattern):
    require(type(v)is str and pattern.fullmatch(v) is not None,"Exact "+name)
    return v


def truth(v,name):
    require(v is True,name+" required")


def equal(a,b,name):
    require(type(a)is type(b) and a==b,name)


def counts(v,name,expected):
    require(type(v)is list and len(v)==len(expected) and all(type(x)is int for x in v),
            "Exact "+name+" counts")
    equal(v,expected,name+" count mismatch")


def position(v):
    require(type(v)is list and len(v)==3 and all(type(x)is int and abs(x)<=10**12 for x in v),
            "Exact integer millimetre placement")
    return tuple(v)


def process(v):
    exact(v,"pid start_unix_us","process identity")
    pid=uint(v["pid"],"process PID");require(pid<=0xffffffff,"Process PID bounds")
    return (pid,uint(v["start_unix_us"],"process start"))


def context(v):
    exact(v,"world seed combined dll pair profile owner","frozen context")
    uint(v["world"],"world");uint(v["seed"],"seed",True);uint(v["owner"],"owner")
    token(v["combined"],"combined commit",SHA40);token(v["dll"],"DLL fingerprint",SHA64)
    token(v["pair"],"cold pair",PAIR)
    # Alias only, never a user save or path.
    token(v["profile"],"isolated profile alias",re.compile(r"Foundry-WetTwig-[a-f0-9]{32}"))
    equal(v["profile"],"Foundry-WetTwig-"+v["pair"],"profile/pair identity")
    return v


def masses(v,name):
    require(type(v)is list and len(v)==2,name+" dry/water mass pair")
    return (uint(v[0],name+" dry mg",True),uint(v[1],name+" water mg",True))


def transaction(v,name,seen):
    value=uint(v,name)
    require(value not in seen,"Duplicate accepted transaction "+name)
    seen.add(value)
    return value


def check_record(record):
    exact(record,"schema case observation_scope context steps","journey")
    equal(record["schema"],1,"schema revision")
    require(type(record["schema"]) is int,"schema integer")
    equal(record["case"],CASE,"case identity")
    # Native emission/admission has not been implemented. A portable fixture
    # cannot label itself native and pass by providing plausible data.
    equal(record["observation_scope"],"portable_fixture","native evidence adapter NOT_RUN")
    ctx=context(record["context"]);steps=record["steps"]
    require(type(steps)is list and len(steps)==len(STEPS),"Every planned step must be explicit")
    first_gap=None;completed=[];seen=set();history_owner={};item_current={}
    # An old history remains bound to its original item forever. A new history
    # for an existing item is allowed only at a named observed transition.
    def observe(r, where, previous=None):
        item,history=r
        require(history not in history_owner or history_owner[history]==item,
                "History cannot be reassigned to another item: "+where)
        if item in item_current and item_current[item]!=history:
            require(previous==(item,item_current[item]) and history not in history_owner,
                    "Changed item history without observed exact lineage: "+where)
        history_owner[history]=item
        item_current[item]=history
    twig=None;current=None;craft_ref=None;write_process=None;stock_hash=None
    install_tx=None;place_mm=None;slot=None;structure=None;carrier=None;durable=None;provenance=None
    for expected,step in zip(STEPS,steps):
        require(type(step)is dict and step.get("name")==expected,"Wrong or out-of-order step: "+expected)
        outcome=step.get("outcome")
        if outcome!="OBSERVED":
            exact(step,"name outcome reason","blocked step")
            require(outcome in ("FAIL","NOT_RUN") and type(step["reason"])is str and
                    0<len(step["reason"])<=500,"Explicit failed/unrun reason")
            if first_gap is None:first_gap={"step":expected,"outcome":outcome,"reason":step["reason"]}
            else:require(outcome=="NOT_RUN","Dependent step must be NOT_RUN after first failure/gap")
            continue
        require(first_gap is None,"No dependent observation after "+str(first_gap))
        exact(step,"name outcome observed","observed step")
        o=step["observed"]
        if expected=="gather":
            exact(o,"item source_tree source_species source_state wet_patch material masses_mg condition_ppm world_revision custodian source_counts custody_count tx process ordinary_action","gather")
            twig=ref(o["item"],"gathered twig");observe(twig,"gather");uint(o["source_tree"],"source tree")
            equal(o["source_species"],"oak","Fallen oak source");equal(o["source_state"],"fallen","Fallen twig")
            truth(o["wet_patch"],"wet source habitat")
            uint(o["material"],"material");twig_mass=masses(o["masses_mg"],"wet twig")
            require(twig_mass[0]>0 and twig_mass[1]>0,"Actual wet twig has distinct dry and water mass")
            require(uint(o["condition_ppm"],"condition",True)<=1000000,"Condition ppm bounds")
            revision=uint(o["world_revision"],"world revision")
            equal(o["custodian"],ctx["owner"],"gather owner");counts(o["source_counts"],"one source removal",[1,0])
            require(type(o["custody_count"])is int and o["custody_count"]==1,"One gathered custodian")
            transaction(o["tx"],"gather transaction",seen);write_process=process(o["process"])
            truth(o["ordinary_action"],"ordinary gathering action")
        elif expected=="store_select":
            exact(o,"stack_id before after selected metric_ref imperial_ref selected_masses_mg split_ref remaining_after_split split_member_count ordinary_controls tx","store/select")
            uint(o["stack_id"],"stack")
            before=refs(o["before"],"before stack");after=refs(o["after"],"after stack")
            require([x[0]for x in before]==sorted(x[0]for x in before),"Stable original stack order")
            require(twig[0] not in {x[0]for x in before} and twig[1] not in {x[1]for x in before},
                    "No previous duplicate twig")
            equal(set(after),set(before)|{twig},"Storage must add only exact gathered item")
            for r in before:observe(r,"original stack")
            for r in after:observe(r,"stored stack")
            require([x[0]for x in after]==sorted(x[0]for x in after),"Stable member order")
            for field in ("selected","metric_ref","imperial_ref","split_ref"):
                equal(ref(o[field],field),twig,"Same exact selected twig across display units")
            equal(masses(o["selected_masses_mg"],"selected masses"),twig_mass,"Units do not mutate material")
            equal(refs(o["remaining_after_split"],"remaining split stack"),before,"Split retains all unselected identities")
            require(type(o["split_member_count"])is int and o["split_member_count"]==1,"Exactly one selected split member")
            truth(o["ordinary_controls"],"ordinary inventory controls")
            transaction(o["tx"],"store transaction",seen)
        elif expected=="craft":
            exact(o,"recipe available_inputs_before inputs output output_masses_mg residue_masses_mg evaporated_water_mg parents stock_before stock_after tx ordinary_bench","craft")
            uint(o["recipe"],"recipe")
            ins=o["inputs"];require(type(ins)is list and 1<=len(ins)<=16,"Bounded actual inputs")
            available=refs(o["available_inputs_before"],"observed pre-commit bench custody",16)
            require(twig in available,"Pre-commit bench custody retains selected twig")
            require(not {r[0]for r in available}&{r[0]for r in before},
                    "Original unselected stack members must remain unrelated stock")
            for r in available:observe(r,"pre-commit bench custody")
            used=[];dry=water=0
            for i in ins:
                exact(i,"ref masses_mg counts","craft input");r=ref(i["ref"],"input")
                m=masses(i["masses_mg"],"input");require(m[0]+m[1]>0,"Nonempty physical input");counts(i["counts"],"single consumption",[1,0])
                require(r in available,"Craft input must match observed pre-commit bench custody")
                observe(r,"craft consumption")
                if r==twig:equal(m,twig_mass,"Same wet twig material facts")
                used.append(r);dry+=m[0];water+=m[1]
            require(len({r[0]for r in used})==len(used) and len({r[1]for r in used})==len(used)
                    and used.count(twig)==1,"Exactly one original twig, unique inputs")
            equal(set(available),set(used),"Exact observed consumed custody set")
            equal(refs(o["parents"],"output provenance",16),used,"Output provenance exact consumed identity order")
            craft_ref=ref(o["output"],"crafted output");current=craft_ref
            require(craft_ref[0] not in {r[0] for r in used+after} and craft_ref[1] not in {r[1] for r in used+after},
                    "Output must have new item and history identity")
            observe(craft_ref,"new crafted output")
            require(dry<=U64 and water<=U64,"Native mass total bounds")
            od,ow=masses(o["output_masses_mg"],"output");rd,rw=masses(o["residue_masses_mg"],"residue")
            require(od>0,"Nonempty crafted output")
            equal(dry,od+rd,"Dry mass conserved");equal(water,ow+rw+uint(o["evaporated_water_mg"],"evaporated water",True),"Water tracked separately")
            stock_hash=token(o["stock_before"],"unrelated stock before",SHA64)
            equal(token(o["stock_after"],"unrelated stock after",SHA64),stock_hash,"Unrelated stock unchanged")
            transaction(o["tx"],"craft transaction",seen);truth(o["ordinary_bench"],"ordinary bench action")
        elif expected=="carry":
            exact(o,"previous item from_support to_support owner source_counts destination_counts manifest tx physical_carry","carry")
            equal(ref(o["previous"],"carried previous"),current,"Carry must use crafted object")
            next_ref=ref(o["item"],"carried object");equal(next_ref[0],current[0],"Carry item identity preserved")
            observe(next_ref,"carry",current)
            current=next_ref
            source=uint(o["from_support"],"from support");carrier=uint(o["to_support"],"to support")
            require(source!=carrier,"Actual support transfer");equal(o["owner"],ctx["owner"],"Carry owner")
            counts(o["source_counts"],"cargo leaves old support",[1,0]);counts(o["destination_counts"],"cargo arrives at new support",[0,1])
            token(o["manifest"],"cargo manifest",SHA64);transaction(o["tx"],"carry transaction",seen)
            truth(o["physical_carry"],"physical carry")
        elif expected=="place":
            exact(o,"previous item structure slot position_mm owner from_support installed_count loose_count tx stale_install_rejected reply_withheld physical_place","place")
            equal(ref(o["previous"],"installation parent"),current,"Placement parent exact carried object")
            placed=ref(o["item"],"installed item")
            equal(placed[0],current[0],"Installation retains crafted item identity")
            require(placed[1] not in history_owner,"Installation requires new history event")
            observe(placed,"installation",current);current=placed;structure=uint(o["structure"],"structure");slot=uint(o["slot"],"structure slot")
            place_mm=position(o["position_mm"]);equal(o["owner"],ctx["owner"],"Install owner")
            equal(o["from_support"],carrier,"Install from exact transport support")
            require(type(o["installed_count"])is int and o["installed_count"]==1 and type(o["loose_count"])is int and o["loose_count"]==0,"One installed item, no loose duplicate")
            install_tx=transaction(o["tx"],"installation transaction",seen)
            truth(o["stale_install_rejected"],"stale second installation")
            truth(o["reply_withheld"],"interrupted after commitment before reply")
            truth(o["physical_place"],"physical placement")
        elif expected=="save":
            exact(o,"world world_revision profile item owner structure slot position_mm snapshot provenance journal_tx journal_count twig_count loose_count installed_count stock_digest durable_commit","save")
            equal(o["world"],ctx["world"],"Save world");require(uint(o["world_revision"],"save world revision")>=revision,"World revision cannot go backward")
            saved_revision=o["world_revision"];equal(o["profile"],ctx["profile"],"Save isolated profile")
            equal(ref(o["item"],"saved object"),current,"Same installed item/history")
            equal(o["owner"],ctx["owner"],"Save owner");equal(o["structure"],structure,"Save structure");equal(o["slot"],slot,"Save slot")
            equal(position(o["position_mm"]),place_mm,"Save exact position")
            durable=token(o["snapshot"],"durable snapshot",SHA64);provenance=token(o["provenance"],"provenance digest",SHA64)
            equal(o["journal_tx"],install_tx,"Save exact accepted transaction")
            for f,v in (("journal_count",1),("twig_count",0),("loose_count",0),("installed_count",1)):
                require(type(o[f])is int and o[f]==v,"Save "+f)
            equal(token(o["stock_digest"],"saved unrelated stock",SHA64),stock_hash,"Save unrelated stock")
            truth(o["durable_commit"],"durable save commit before exit")
        elif expected=="write_exit":
            exact(o,"process terminal_observed terminal_unix_us exit_code","write process exit")
            equal(process(o["process"]),write_process,"Exit same write process identity")
            truth(o["terminal_observed"],"independent terminal observation")
            terminated=uint(o["terminal_unix_us"],"actual terminal time");require(terminated>=write_process[1],"Terminal precedes process start")
            require(type(o["exit_code"])is int and -(1<<31)<=o["exit_code"]<=0xffffffff,"Actual terminal exit code")
        elif expected=="resume":
            exact(o,"process world world_revision profile pair combined dll item owner structure slot position_mm snapshot provenance journal_tx journal_count twig_count loose_count installed_count stock_digest replay_outcome recovered_before_replay","cold resume")
            resumed_process=process(o["process"])
            require(resumed_process!=write_process and resumed_process[1]>terminated,"Fresh process (PID plus start identity) after write terminal, not map reload")
            for f in ("world","profile","pair","combined","dll","owner"):
                equal(o[f],ctx[f],"Cold "+f+" identity")
            equal(o["world_revision"],saved_revision,"Cold exact accepted world revision")
            equal(ref(o["item"],"restored item"),current,"Same installed item/history after cold restart")
            equal(o["structure"],structure,"Restored structure");equal(o["slot"],slot,"Restored slot")
            equal(position(o["position_mm"]),place_mm,"Restored exact position")
            equal(token(o["snapshot"],"loaded snapshot",SHA64),durable,"Cold same durable snapshot")
            equal(token(o["provenance"],"loaded provenance",SHA64),provenance,"Cold same provenance")
            equal(o["journal_tx"],install_tx,"Cold same accepted transaction")
            for f,v in (("journal_count",1),("twig_count",0),("loose_count",0),("installed_count",1)):
                require(type(o[f])is int and o[f]==v,"Cold "+f)
            equal(token(o["stock_digest"],"restored unrelated stock",SHA64),stock_hash,"Cold unrelated stock")
            equal(o["replay_outcome"],"Replay","Retry acknowledges existing commitment, not second install")
            truth(o["recovered_before_replay"],"cold state read before retry")
        completed.append(expected)
    return {"case":CASE,"portable_contract":"COMPLETE" if not first_gap else "BLOCKED",
            "first_gap":first_gap,"checked_steps":completed,
            "native_outcome":"NOT_RUN","native_hook_admitted":False,
            "peer_race_outcome":"NOT_RUN","full_homestead_outcome":"NOT_RUN",
            "publication_authority":False}


def strict_json(raw):
    def object_pairs(pairs):
        out={}
        for key,value in pairs:
            require(key not in out,"Duplicate JSON field: "+key)
            out[key]=value
        return out
    def constant(value):
        raise ValueError("Nonfinite JSON value: "+value)
    return json.loads(raw,object_pairs_hook=object_pairs,parse_constant=constant)


def main(argv=None):
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("record",type=Path);p.add_argument("--sha256",required=True)
    a=p.parse_args(argv)
    try:
        require(a.record.is_file()and a.record.stat().st_size<=MAX,"Bounded observation record")
        with a.record.open("rb") as f:raw=f.read(MAX+1)
        require(len(raw)<=MAX,"Bounded observation bytes");equal(hashlib.sha256(raw).hexdigest(),a.sha256,"Exact input bytes")
        r=check_record(strict_json(raw));print(json.dumps(r,indent=2));return 0
    except (ValueError,KeyError,TypeError,OSError)as exc:
        print(json.dumps({"case":CASE,"portable_contract":"REFUSED","reason":str(exc),
                          "native_outcome":"NOT_RUN","publication_authority":False}));return 2


if __name__=="__main__":
    sys.exit(main())
