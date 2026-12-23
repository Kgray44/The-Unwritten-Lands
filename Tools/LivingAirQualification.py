"""Additional exact-package paired native soaring trial; not a release override."""
import json
import sys
import time
import Package as P
import PracticeQualification as Q

def main():
    if len(sys.argv)!=3 or not P.D_ONLY:raise SystemExit("Usage: LivingAirQualification.py BUILD EXACT_SHA (D-only)")
    seq=int(sys.argv[1]);sha=sys.argv[2]
    with P.lock("worker"):
        if P.ACTIVE.exists() or P.PENDING.exists():raise RuntimeError("Canonical build owns native qualification")
        job=P.load(P.LATEST)
        if job["id"]!=seq or job["sha"]!=sha or P.load(P.LOG/f"{seq:03}-verified.json")!=job:raise RuntimeError("Exact verified package required")
        Q.check_manifest(job,P)
        P.player_window();P.preflight()
        attempt=str(time.time_ns());profile=P.ROOT/"Tests"/f"WayfinderTest-Kestrel-LivingSoar-{seq}-{attempt}"
        r=Q.phase(job,profile,"KestrelLivingSoar","-GenesisKestrelProbe=LivingSoar","LIVING_SOAR_RIDGE PASS",attempt,P)
        log=P.LOG/f"{seq:03}-KestrelLivingSoar-{attempt}.log"
        data=log.read_text(errors="replace") if log.exists() else ""
        r["sustained_soaring_verified"]=r["status"]=="pass" and "LIVING_SOAR_SUSTAINED PASS" in data
        P.write(P.LOG/f"{seq:03}-LivingSoar-{attempt}.json",{"id":seq,"sha":sha,"result":r})
        print(json.dumps(r),flush=True)
        return 0 if r["status"]=="pass" else 1

if __name__=="__main__":raise SystemExit(main())
