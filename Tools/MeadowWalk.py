"""Run one side of a real first-person meadow walk without moving the camera by script."""
from pathlib import Path
import argparse, re, sys
import UnrealLease, Package as host

p=argparse.ArgumentParser()
p.add_argument("arm", choices=("Stock","Living"))
p.add_argument("letter", choices="ABCDEFGHIJKLMNOPQRSTUVWXYZ")
p.add_argument("--cook",type=int,metavar="SLOT",help="Published slot for this arm")
a=p.parse_args()
if a.cook is not None and a.cook < 1:
    p.error("--cook requires a positive published slot")
if not __debug__:
    p.error("Run with assertions enabled for receipt and route checks")
job="MeadowWalk-"+("Cook" if a.cook else "Editor")+a.arm+a.letter
profile=host.ROOT/"Tests"/job
log=host.LOG/(job+".log")
assert not profile.exists() and not log.exists()
if a.cook:
    number=a.cook
    receipt=host.load(host.SLOTS/str(number)/"receipt.json")
    assert receipt["id"]==number and host.wildlife_required(receipt)==(a.arm=="Living")
    for status in ("published","verified"):
        assert host.load(host.LOG/f"{number:03}-{status}.json")==receipt
    print(f"Published slot {number:03} revision {receipt['sha']}",flush=True)
    cmd=[host.SLOTS/str(number)/"Windows/UnwrittenLands/Binaries/Win64/UnwrittenLands.exe"]
else:
    cmd=[host.UE/"Engine/Binaries/Win64/UnrealEditor.exe",Path("UnwrittenLands.uproject").resolve(),
         "/Game/UnwrittenLands/Worlds/Maps/L_Windward","-game","-NoAutoRecompile","-NoLiveCoding","-NoP4",
         "-NoRestoreOpenAssets","-FreeGaze","-FieldCamera","-LivingWilds" if a.arm=="Living" else "-NoLivingWilds"]
keys={20:"Input.+key V",21:"Input.-key V",60:"Input.+key W",204:"Input.-key W"}
shots=[i for i in range(48,228) if i not in keys]
keys.update({i:"Shot" for i in shots})
cmd+=["-unattended","-SaveToUserDir","-RenderOffscreen","-WaymarkTest","-WildsAudit","-Windowed",
      "-ForceRes","-ResX=1280","-ResY=720","-Deterministic","-fps=24","-seconds=11",
      "-UserDir="+profile.as_posix(),"-abslog="+log.as_posix(),"-ExecCmds=CsvProfile FRAMES=244",
      "-LogCmds=LogCharacterMovement VeryVerbose","-csvExecCmds="+",".join(f"{k}:{v}" for k,v in sorted(keys.items()))]
rc=UnrealLease.run("core",job,8<<30,6<<30,[sys.executable,"-B","-c","import sys,subprocess;sys.exit(subprocess.call(sys.argv[1:]))",*map(str,cmd)],wait=180)
if rc: sys.exit(rc)
data=log.read_text(errors="replace")
assert "GENESIS_ISLAND digest=84a44bd3" in data and "LogExit: Exiting." in data
assert "GENESIS_DISCOVERY gaze=active field=ready" in data
assert not re.search("Ensure condition failed|Fatal error|: Error:",data)
if a.arm=="Living":
    assert host.wildlife_visible(data)
    # The sighting is brief. Require a rabbit to react and subsequently relax.
    alarm=re.findall(r"WILDS_ALARM kind=5 clock=([\d.]+) target=([01])",data)
    assert len(alarm)>=2 and alarm[0][1]=="1" and alarm[1][1]=="0"
    assert float(alarm[0][0])<float(alarm[1][0])
else:
    assert "WILDS_SURVEY" not in data and "WILDS_VIEW" not in data
frames=sorted((profile/"Saved/Screenshots").glob("*/*.png"))
xs=re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location X=([\d.-]+)",data)
print(len(frames),len(shots),xs[-1],frames[:1])
assert len(frames)==len(shots) and float(xs[-1])-float(xs[0])>1800.
