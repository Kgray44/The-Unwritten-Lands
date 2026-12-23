"""Additional exact-package paired native soaring trial; not a release override."""
import json
import re
import sys
import time
import Package as P
import PracticeQualification as Q

def hitch_evidence(data,requested):
    # Verify the actual component's dt between the test injection and recovery,
    # not merely the requested sleep or a hitch in some unrelated frame.
    inject=data.find(f"LIVING_HITCH_INJECT requested={requested:.3f}")
    recover=data.find(f"LIVING_HITCH_RECOVERED requested={requested:.3f}",max(inject,0))
    if inject<0 or recover<=inject:return None
    dts=[float(x) for x in re.findall(r"LIVING_AIR_HITCH native_dt=(\d+\.\d+)",data[inject:recover])]
    hit=[d for d in dts if requested*.9<=d<=1.]
    return max(hit) if hit else None

def main():
    if len(sys.argv) not in (3,4) or not P.D_ONLY:raise SystemExit("Usage: LivingAirQualification.py BUILD EXACT_SHA [ridge|thermal|hitch250|hitch500] (D-only)")
    mode=sys.argv[3] if len(sys.argv)==4 else "ridge"
    if mode not in ("ridge","thermal","hitch250","hitch500"):raise ValueError("Unknown native comparison")
    seq=int(sys.argv[1]);sha=sys.argv[2]
    with P.lock("worker"):
        if P.ACTIVE.exists() or P.PENDING.exists():raise RuntimeError("Canonical build owns native qualification")
        job=P.load(P.LATEST)
        if job["id"]!=seq or job["sha"]!=sha or P.load(P.LOG/f"{seq:03}-verified.json")!=job:raise RuntimeError("Exact verified package required")
        Q.check_manifest(job,P)
        P.player_window();P.preflight()
        attempt=str(time.time_ns());profile=P.ROOT/"Tests"/f"WayfinderTest-Kestrel-LivingSoar-{seq}-{attempt}"
        selector,token={"ridge":("LivingSoar","LIVING_SOAR_RIDGE PASS"),"thermal":("LivingThermal","LIVING_SOAR_THERMAL PASS"),"hitch250":("LivingHitch250","LIVING_HITCH_PASS"),"hitch500":("LivingHitch500","LIVING_HITCH_PASS")}[mode]
        name="Kestrel"+selector
        r=Q.phase(job,profile,name,"-GenesisKestrelProbe="+selector,token,attempt,P)
        log=P.LOG/f"{seq:03}-{name}-{attempt}.log"
        data=log.read_text(errors="replace") if log.exists() else ""
        r["sustained_soaring_verified"]=r["status"]=="pass" and "LIVING_SOAR_SUSTAINED PASS" in data
        r["thermal_circle_verified"]=r["status"]=="pass" and "LIVING_THERMAL_CIRCLE PASS" in data
        if mode.startswith("hitch"):
            r["native_hitch_seconds"]=hitch_evidence(data,float(mode.removeprefix("hitch"))/1000.)
            if r["status"]=="pass" and r["native_hitch_seconds"] is None:r["status"]="fail"
        P.write(P.LOG/f"{seq:03}-LivingAir-{mode}-{attempt}.json",{"id":seq,"sha":sha,"result":r})
        print(json.dumps(r),flush=True)
        return 0 if r["status"]=="pass" else 1

if __name__=="__main__":raise SystemExit(main())
