"""Real packaged graphics controls under a private native lease; never uses an owner profile."""
import argparse
from pathlib import Path
import re
import sys

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
import Package as host
import UnrealLease

OPEN=("Open","Settings","Graphics","Lighting")
ROUTES={
    "apply": ("Off",*OPEN,"Recommended","Apply","PendingOn","Close"),
    "restart": ("On","Shot","ProfileGPU",*OPEN,"Lumen","Apply","LiveOff","Close","Shot",
                *OPEN,"Lumen","Sun","Apply","LiveOn","Close","Shot","ProfileGPU",
                *OPEN,"Master","Apply","PendingOff","Close"),
    "off_restart": ("Off","Shot"),
}


def check(slot, name):
    key=f"BookRoute-Radiance{slot}-{name}"
    profile=host.ROOT/"Tests"/key
    receipt=host.load(host.SLOTS/str(slot)/"receipt.json")
    if receipt["id"]!=slot or profile.exists():
        raise RuntimeError("Require an exact slot and a new private profile")
    for stamp in ("verified","published"):
        if host.load(host.LOG/f"{slot:03}-{stamp}.json")["sha"]!=receipt["sha"]:
            raise RuntimeError("Unverified or changed slot")
    exe=host.SLOTS/str(slot)/"Windows/UnwrittenLands/Binaries/Win64/UnwrittenLands.exe"
    for phase,route in ROUTES.items():
        log=host.LOG/f"{key}-{phase}.log"
        if log.exists():
            raise FileExistsError(log)
        frames=120
        events=[]
        commands=[]
        for item in route:
            if item in ("Shot","ProfileGPU"):
                events.append(f"{frames}:{item}")
                frames+=90
            else:
                commands.append("Radiance"+item)
                events.append(f"{frames}:Genesis.BookRoute Radiance{item}")
                frames+=18
        frames+=120
        args=[exe,"-unattended","-RenderOffscreen","-NoSound","-NoSplash","-BookRoute",
              "-WaymarkTest","-SaveToUserDir","-WayfinderSkipFront","-RadiancePackagedProof",
              f"-UserDir={profile}",f"-abslog={log}","-Windowed","-ForceRes","-ResX=1280","-ResY=720",
              "-Deterministic","-fps=30",f"-seconds={frames//30+5}",
              f"-ExecCmds=CsvProfile FRAMES={frames}", "-csvExecCmds="+",".join(events)]
        rc=UnrealLease.run("core",key+"-"+phase,8<<30,4<<30,list(map(str,args)),wait=160)
        if rc:
            raise SystemExit(rc)
        text=log.read_text(errors="replace")
        if not host.matches_build(text,receipt) or "LogExit: Exiting" not in text or re.search("Fatal error|Ensure condition failed|GENESIS_SMOKE YIELD|: Error:",text):
            raise RuntimeError(f"{phase} exact native revision or graceful exit failed")
        observed=re.findall(r"RADIANCE_QUAL command=(\w+) ok=(\d)",text)
        if observed!=[(command,"1") for command in commands]:
            raise RuntimeError(f"{phase} actual menu and renderer state failed: {observed}")
        if phase=="restart":
            for path in ("LumenScreenProbeGatherHardwareRayTracing","ReflectionHardwareRayTracing","RayTracingScene"):
                if path not in text:
                    raise RuntimeError(f"GPU profiler did not attest {path}")
        print(phase, "PASS", len(commands), "private rendered route commands")
    print("PASS actual packaged on/off cold starts, live hardware Lumen/sun/mist controls, GPU path events")


if __name__=="__main__":
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("slot",type=int)
    cli.add_argument("name")
    a=cli.parse_args()
    if not re.fullmatch("[A-Za-z0-9]{1,24}",a.name) or a.slot<1:
        cli.error("Need a numbered slot and fresh alphanumeric trial name")
    check(a.slot,a.name)
