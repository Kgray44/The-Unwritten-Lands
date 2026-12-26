"""Independent authored Lantern Hollow native normal-menu travel witness.

The comparison twin's qualification never substitutes for this reference
visit. Commands are limited to the existing private development route guard.
"""
from pathlib import Path
import argparse,json,math,re
from Compare import save_snapshot

def route():
    commands=[
        (205,"Genesis.BookRoute LanternValleys"),(410,"Genesis.BookRoute LanternReference"),
        (510,"Genesis.BookRoute LanternReferenceConfirm"),
        (1150,"Genesis.BookRoute LanternReferenceCheck"),(1180,"Shot"),
        (1210,"Input.+key W"),(1300,"Input.-key W"),
        (1360,"Genesis.BookRoute LanternReferenceCheck"),(1400,"Shot"),
        (1450,"Genesis.BookRoute LanternOpen"),(1500,"Genesis.BookRoute LanternReturn"),
        (1580,"Genesis.BookRoute LanternReturn"),(2200,"Genesis.BookRoute LanternReferenceBackCheck")]
    return ",".join(f"{n}:{cmd}" for n,cmd in commands)

def inspect(log,before,after):
    text=log.read_text(errors="replace")
    if ("Fatal error" in text or "Ensure condition failed" in text or "LogExit: Exiting." not in text or
            text.count("Log file closed,")!=1 or re.search(r"LANTERN_ROUTE command=\S+ ok=0",text)):
        raise ValueError("Native reference visit failed or did not exit cleanly")
    for command in ("LanternValleys","LanternReference","LanternReferenceConfirm","LanternOpen","LanternReferenceBackCheck"):
        if text.count(f"LANTERN_ROUTE command={command} ok=1")!=1:
            raise ValueError(f"Missing normal reference route action {command}")
    if text.count("LANTERN_ROUTE command=LanternReturn ok=1")!=2:
        raise ValueError("Reference departure and confirmation not both witnessed")
    visits=re.findall(r"LANTERN_REFERENCE map=(\S+) grounded=1 xyz=([-.,\d]+)",text)
    if len(visits)!=2 or any(not m.endswith("L_LanternHollow") for m,_ in visits):
        raise ValueError("Expected two grounded visits in actual authored reference")
    a,b=[tuple(map(float,p.split(","))) for _,p in visits]
    if len(a)!=3 or len(b)!=3 or not all(map(math.isfinite,(*a,*b))):
        raise ValueError("Invalid physical reference position")
    walked=math.dist(a[:2],b[:2])
    if walked<100:raise ValueError("No actual grounded player walk in original reference")
    returns=re.findall(r"LANTERN_REFERENCE_RETURN map=(\S+) ready=1",text)
    if len(returns)!=1 or not returns[0].endswith("L_Windward"):
        raise ValueError("No actual reference return to Windward")
    if not before or before!=after:raise ValueError("Original disposable seeded save was missing or modified")
    return {"status":"PASS","actual_reference_world":visits[0][0],"grounded_walk_m":walked*.01,
            "returned_world":returns[0],"original_save":"byte-identical",
            "limitations":"Private rendered native traversal only; inspect actual screenshot evidence separately."}
if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__);p.add_argument("--route",action="store_true");p.add_argument("--log",type=Path);p.add_argument("--before",type=Path);p.add_argument("--after",type=Path);a=p.parse_args()
    if a.route:print(route())
    elif a.log and a.before and a.after:
        print(json.dumps(inspect(a.log,save_snapshot(a.before),save_snapshot(a.after)),indent=2))
    else:p.error("Choose --route or --log/--before/--after")
