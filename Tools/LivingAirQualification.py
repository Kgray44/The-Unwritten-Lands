"""Additional exact-package paired native soaring trial; not a release override."""
import json
import sys
import time
import Package as P
import PracticeQualification as Q

def main():
    if len(sys.argv) not in (3,4) or not P.D_ONLY:raise SystemExit("Usage: LivingAirQualification.py BUILD EXACT_SHA [ridge|thermal] (D-only)")
    mode=sys.argv[3] if len(sys.argv)==4 else "ridge"
    if mode not in ("ridge","thermal"):raise ValueError("Unknown native comparison")
    seq=int(sys.argv[1]);sha=sys.argv[2]
    with P.lock("worker"):
        if P.ACTIVE.exists() or P.PENDING.exists():raise RuntimeError("Canonical build owns native qualification")
        job=P.load(P.LATEST)
        if job["id"]!=seq or job["sha"]!=sha or P.load(P.LOG/f"{seq:03}-verified.json")!=job:raise RuntimeError("Exact verified package required")
        Q.check_manifest(job,P)
        P.player_window();P.preflight()
        attempt=str(time.time_ns());profile=P.ROOT/"Tests"/f"WayfinderTest-Kestrel-LivingSoar-{seq}-{attempt}"
        name="KestrelLivingSoar" if mode=="ridge" else "KestrelLivingThermal"
        r=Q.phase(job,profile,name,"-GenesisKestrelProbe="+("LivingSoar" if mode=="ridge" else "LivingThermal"),"LIVING_SOAR_RIDGE PASS" if mode=="ridge" else "LIVING_SOAR_THERMAL PASS",attempt,P)
        log=P.LOG/f"{seq:03}-{name}-{attempt}.log"
        data=log.read_text(errors="replace") if log.exists() else ""
        r["sustained_soaring_verified"]=r["status"]=="pass" and "LIVING_SOAR_SUSTAINED PASS" in data
        r["thermal_circle_verified"]=r["status"]=="pass" and "LIVING_THERMAL_CIRCLE PASS" in data
        P.write(P.LOG/f"{seq:03}-LivingAir-{mode}-{attempt}.json",{"id":seq,"sha":sha,"result":r})
        print(json.dumps(r),flush=True)
        return 0 if r["status"]=="pass" else 1

if __name__=="__main__":raise SystemExit(main())
