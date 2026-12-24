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


SWOOP_SAMPLE=re.compile(r"LIVING_SWOOP_SAMPLE time=("+NUM+r") altitude_m=("+NUM+r") velocity_ms=\(("+NUM+r"),("+NUM+r"),("+NUM+r")\) airspeed_ms=("+NUM+r") held=([01])(?=\s|$)")

def swoop_witness(text,*,high_dive=False):
    """Real calm-air energy exchange from independently parsed, simultaneous
    native position and velocity samples, including exact pull-release tick."""
    if text.count("LIVING_SWOOP PASS")!=1 or "LIVING_CALM PASS" not in text or "KESTREL_NATIVE_PROBE FAIL" in text:return None
    start=text.find("LIVING_SWOOP_INPUT ");end=text.find("LIVING_SWOOP_RECOVERY ",max(start,0))
    if start<0 or end<=start:return None
    rows=[tuple(map(float,m.groups())) for m in SWOOP_SAMPLE.finditer(text[start:end])]
    if len(rows)<3 or any(not all(math.isfinite(v) for v in x) for x in rows):return None
    if any(not 0<b[0]-a[0]<=.30 for a,b in zip(rows,rows[1:])):return None
    if any(x[0]<0 or x[5]<0 or abs(x[5]-math.sqrt(sum(v*v for v in x[2:5])))>.002 for x in rows):return None
    part=[x for x in rows if x[6]==1]
    if len(part)<3 or rows[-1][6]!=1 or part[0][5]<(38. if high_dive else 18.):return None
    low=part[0];best=None;target=5. if high_dive else 3.
    for row in part[1:]:
        if row[1]<low[1]:low=row
        rise=row[1]-low[1]
        if rise<target or row[5]<12. or row[4]<=0.:continue
        lost=.5*(sum(v*v for v in low[2:5])-sum(v*v for v in row[2:5]))
        if lost<=0 or 9.81*rise-lost>10.:continue
        if best is None or rise>best["rise_with_speed_m"]:
            best={"rise_with_speed_m":rise,"retained_air_speed_ms":row[5],"kinetic_loss_j_kg":lost,"potential_gain_j_kg":9.81*rise,"energy_conversion_ratio":9.81*rise/lost,"low_time_s":low[0],"high_time_s":row[0]}
    return best

def cruise_dive_witness(text):
    """Require a deliberate post-launch W transition to the actual negative
    flap excursion. A held launch sprint may be true neutral."""
    if "KESTREL_NATIVE_PROBE FAIL" in text:return None
    release=re.search(r"KESTREL_CRUISE_DIVE release_launch_W=1 stable_s=("+NUM+r") height_m=("+NUM+r")(?: loaded_s=("+NUM+r"))?",text)
    if not release:return None
    fresh=re.search(r"KESTREL_CRUISE_DIVE_INPUT fresh_W=1 pitch_deg=("+NUM+r") airspeed_ms=("+NUM+r")",text[release.end():])
    if not fresh:return None
    start=release.end()+fresh.end()
    witness=re.search(r"KESTREL_CRUISE_DIVE_WITNESS flap_deg=("+NUM+r") pitch_deg=("+NUM+r") airspeed_ms=("+NUM+r")",text[start:])
    if not witness:return None
    recovery=re.search(r"KESTREL_CRUISE_DIVE_RECOVERY pilot_released=1 pitch_deg=("+NUM+r")",text[start+witness.end():])
    if not recovery:return None
    stable,height=map(float,release.groups()[:2])
    if stable<3.:
        # A real hitch may interrupt stable time before the witness; the final
        # native matched landing must still establish the original >=3s gate.
        landing=re.search(r"KESTREL_CRUISE landing [^\n]* stable=("+NUM+r")",text[release.end():])
        if (release[3] is None or float(release[3])<3. or not landing
            or float(landing[1])<3. or not re.search(r"LIVING_HITCH_RECOVERED requested=(?:0\.250|0\.500) open=("+NUM+r")",text[:release.start()])
            or not re.search(r"LIVING_HITCH_PASS requested=(?:0\.250|0\.500) landed_and_restored=1",text[release.end():])):return None
    flap,pitch,speed=map(float,witness.groups())
    if height<=18. or flap>=-12. or not 0<speed<100.:return None
    return {"stable_before_s":stable,"height_before_m":height,"flap_deg":flap,"wing_pitch_deg":pitch,"actual_airspeed_ms":speed,"released_pitch_deg":float(recovery[1])}


def wall_scope_hitch(row,text,requested):
    """The historical raw-component-band status is preserved. An explicit
    wall-clock scope can separately pass the engine-capped .5s case."""
    proof=row.get("wall_hitch_evidence")
    if not row.get("wall_hitch_verified") or not proof or row.get("exit")!=0 or "KESTREL_NATIVE_PROBE FAIL" in text:
        return False
    if f"LIVING_HITCH_PASS requested={requested:.3f} landed_and_restored=1" not in text:
        return False
    if proof["wall_s"]<requested or not .124<=proof["accepted_s"]<=.1251:
        return False
    if requested==.5:
        if proof["engine_capped"]:
            return abs(proof["world_cap_s"]-.4)<.005 and abs(proof["component_s"]-proof["world_cap_s"])<.005
        return row.get("native_hitch_seconds") is not None
    return requested==.25 and row.get("native_hitch_seconds") is not None