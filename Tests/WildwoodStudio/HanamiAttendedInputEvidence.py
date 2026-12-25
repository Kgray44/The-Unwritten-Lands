"""Actual native key-edge / physical movement attribution for attended smoke.
No event synthesis, no inferred key attribution from motion alone.
"""
import math
KEYS={"W","A","S","D"}
def pos(z,key="position_cm"):
    v=list(map(float,z[key].split(",")))
    if len(v)!=3 or not all(math.isfinite(x) for x in v):raise ValueError("Nonfinite actual vector")
    return v
def actual_movement(rows,edges):
    """Require two true eligible pressed/released edges and two distinct
    native grounded movement samples above 10 cm/s, each causally after
    its own press, within 250 ms and at least 50 cm apart. No threshold cut.
    Rows must come from a single actual admitted visit.
    """
    presses=[];pending={}
    for z in edges:
        if z.get("automation")!="0" or z.get("forwarded")!="1":raise ValueError("Not actual forwarded edge")
        if z.get("logical") not in KEYS or not z.get("physical"):raise ValueError("Not native movement key")
        eligible=all(z.get(k)=="1" for k in ("local","grounded","eligible"))
        t=float(z["time"]);frame=int(z["frame"]);pos(z)
        if not math.isfinite(t):raise ValueError("Nonfinite native time")
        key=(z["physical"],z["logical"])
        if z["edge"]=="pressed":
            if key in pending:raise ValueError("Duplicate native press without release")
            if eligible:pending[key]=(t,frame)
        elif z["edge"]=="released":
            if key not in pending:continue # focus flush before eligible entry
            # A real forwarded release always terminates its matching press.
            # Airborne/menu/otherwise ineligible release cancels the pair;
            # it is not an eligible completed key interval or fallback proof.
            start=pending.pop(key)
            if t<start[0] or frame<start[1]:raise ValueError("Native release precedes press")
            if eligible:presses.append(start)
        else:raise ValueError("Unexpected native edge")
    if len(presses)<2:raise ValueError("Two actual eligible complete press/release pairs required")
    good=[]
    for z in rows:
        if z.get("automation")!="0":raise ValueError("Not actual control")
        if not all(z.get(k)=="1" for k in ("visiting","local","pawn","grounded","ready","eligible")) or z.get("curtain")!="0" or z.get("menu")!="0":continue
        t=float(z["time"]);frame=int(z["frame"]);v=pos(z,"velocity_cm_s");p=pos(z)
        if not math.isfinite(t):raise ValueError("Nonfinite actual time")
        if math.hypot(*v[:2])<=10:continue
        good.append((t,frame,p))
    matched=[];used=set()
    for start in sorted(presses):
        for idx,(t,frame,p) in enumerate(good):
            if idx not in used and t>=start[0] and t-start[0]<=.25 and frame>=start[1]:
                matched.append((start,t,frame,p));used.add(idx);break
    if len(matched)<2:raise ValueError("Two separate causal native movement observations required")
    distance=max(math.dist(a[3][:2],b[3][:2]) for a in matched for b in matched)
    if distance<50.:raise ValueError("Actual horizontal movement too short")
    return dict(actual_complete_native_key_pairs=len(presses),actual_input_attributed_motion_samples=len(matched),actual_max_horizontal_delta_cm=distance,causal_bound_seconds=.25,automation=False)
