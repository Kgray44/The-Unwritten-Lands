"""Independent post-check of exact native probe logs (no Unreal dependency).

A simulator or unit-test fixture cannot establish native evidence. The caller
must separately bind the log to an exact build, profile, and successful exit.
"""
import math
import re

NUM=r"[-+]?(?:\d+(?:\.\d*)?|\.\d+)"
BANK=re.compile(r"KESTREL_PLAYER_BANK_SAMPLE phase=(hold|reverse|release) time=("+NUM+r") bank=("+NUM+r") risk=("+NUM+r") stall=([01]) speed=("+NUM+r") risk_seconds=("+NUM+r")(?=\s|$)")
STEP=re.compile(r"KESTREL_PRACTICE step=(\d+) open=("+NUM+r") speed=("+NUM+r") lift=("+NUM+r") ground=\(("+NUM+r"),("+NUM+r"),("+NUM+r")\).*?pilot_pitch=("+NUM+r") pilot_bank=("+NUM+r") command_trim=("+NUM+r") command_bank=("+NUM+r") hold_pitch=([01]) hold_bank=([01]) altitude_m=("+NUM+r")(?=\s|$)")


def bank_witness(text):
    if text.count("KESTREL_PLAYER_BANK PASS")!=1 or "KESTREL_NATIVE_PROBE FAIL" in text:
        return None
    rows=[(m[1],*map(float,m.groups()[1:])) for m in BANK.finditer(text)]
    if not rows or any(not all(math.isfinite(v) for v in x[1:]) for x in rows):return None
    phases=[x[0] for x in rows]
    if phases!=sorted(phases,key=("hold","reverse","release").index):return None
    if any(not 0<b[1]-a[1]<=.30 for a,b in zip(rows,rows[1:])):return None
    if any(not 0<=x[3]<=1.001 or x[5]<0 or x[6]<0 for x in rows):return None
    held,reverse,release=[[x for x in rows if x[0]==phase] for phase in ("hold","reverse","release")]
    if min(map(len,(held,reverse,release)))<3:return None
    if held[-1][1]-held[0][1]<2.35 or release[-1][1]-release[0][1]<.50:return None
    first=next((i for i,x in enumerate(held) if x[2]>=35.),None)
    if first is None or min(x[2] for x in held[first:])<30.:return None
    high_risk=sum(b[1]-a[1] for a,b in zip(held,held[1:]) if min(a[2],b[2])>30. and min(a[3],b[3])>.67)
    if high_risk<.20 or held[-1][6]<.25:return None
    if reverse[-1][2]>-30. or reverse[-1][1]-reverse[0][1]>4.:return None
    anchor=reverse[-1][2]
    if max(abs(x[2]-anchor) for x in release)>1.51:return None
    return {"held_s":held[-1][1]-held[0][1],"min_achieved_bank_deg":min(x[2] for x in held[first:]),"risk_s_measured":high_risk,"reversed_deg":reverse[-1][2],"released_s":release[-1][1]-release[0][1],"released_drift_deg":max(abs(x[2]-anchor) for x in release),"samples":len(rows)}


def swoop_witness(text,*,high_dive=False):
    """Real calm-air energy exchange, measured at same samples, not separate maxima."""
    if text.count("LIVING_SWOOP PASS")!=1 or "LIVING_CALM PASS" not in text or "KESTREL_NATIVE_PROBE FAIL" in text:return None
    start=text.find("LIVING_SWOOP_INPUT ");end=text.find("LIVING_SWOOP_RECOVERY ",max(start,0))
    if start<0 or end<=start:return None
    rows=[tuple(map(float,m.groups())) for m in STEP.finditer(text[start:end])]
    if len(rows)<3 or any(not all(math.isfinite(v) for v in x) for x in rows):return None
    if any(b[0]<=a[0] for a,b in zip(rows,rows[1:])):return None
    part=[x for x in rows if x[1]>=.99 and x[7]>.5]
    if len(part)<3 or part[0][2]<(38. if high_dive else 18.):return None
    low=part[0];best=None;target=5. if high_dive else 3.
    for row in part[1:]:
        if row[13]<low[13]:low=row
        rise=row[13]-low[13]
        if rise<target or row[2]<12. or row[6]<=0.:continue
        lost=.5*(sum(v*v for v in low[4:7])-sum(v*v for v in row[4:7]))
        if lost<=0 or 9.81*rise-lost>10.:continue
        if best is None or rise>best["rise_with_speed_m"]:
            best={"rise_with_speed_m":rise,"retained_air_speed_ms":row[2],"kinetic_loss_j_kg":lost,"potential_gain_j_kg":9.81*rise,"energy_conversion_ratio":9.81*rise/lost,"low_frame":int(low[0]),"high_frame":int(row[0])}
    return best
