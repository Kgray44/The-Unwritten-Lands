"""No-photography control of a published forest walk via the shared Unreal lease."""
import os
from pathlib import Path
import re
import subprocess
import sys

from Cove import book_route
from CoveDetail import capture, summary
import Package


def run(build,place,tag):
    assert build.isdecimal() and place in Package.BELTS and re.fullmatch("[A-Za-z0-9]+",tag)
    root=Package.ROOT
    assert Path(os.environ["UNWRITTEN_REVIEW_ROOT"]).resolve()==root.resolve()
    assert Path(os.environ["UNWRITTEN_REVIEW_YIELD"]).parent.resolve()==Package.LOG.resolve()
    slot=Package.SLOTS/build
    job=Package.load(slot/"receipt.json")
    assert int(build)==job["id"] and all(Package.load(Package.LOG/f"{build}-{suffix}.json")["sha"]==
        job["sha"] for suffix in ("published","verified"))
    label=f"{build}-{place}Timing{tag}"
    log=Package.LOG/(label+".log")
    profile=root/"Tests"/("BookRoute-"+label)
    assert not profile.exists() and not log.exists()
    commands=book_route("menu",place).split("1120:Shot")[0].strip(",").split(",")
    keys=",".join(c for c in commands if not c.endswith((":Shot","BookRoute Frame")))
    assert keys.endswith("1098:Input.-key W")
    binary=slot/"Windows/UnwrittenLands/Binaries/Win64/UnwrittenLands.exe"
    subprocess.run([binary,"-unattended","-RenderOffscreen","-NoSound","-BookRoute","-CoveMenuReview",
        "-WaymarkTest","-SaveToUserDir",f"-UserDir={profile}","-WildsAudit","-ReachAudit","-ReachVerify",
        "-Windowed","-ForceRes","-ResX=1280","-ResY=720","-Deterministic","-fps=24","-seconds=51",
        "-NoIni",f"-abslog={log}","-ExecCmds=CsvProfile FRAMES=1180",
        "-LogCmds=LogCharacterMovement VeryVerbose",f"-csvExecCmds={keys}"],check=True)
    data=log.read_text(errors="replace")
    assert "LogExit: Exiting." in data and "VERDANT_ARRIVAL placed=1 fallback=0" in data
    assert not re.search(r"Fatal error|Ensure condition|: Error:|CsvExecCommand : Shot",data)
    assert not list((profile/"Saved/Screenshots").rglob("*.png"))
    original=(Package.LOG/f"{build}-{place}Smoke.log").read_text(errors="replace")
    def match(text):
        a=text.index('CsvExecCommand : Input.+key W" [Frame 831]')
        b=text.index('CsvExecCommand : Input.-key W" [Frame 1098]')
        poses=re.findall(r"FindFloor: BP_ThirdPersonCharacter.*?location ([^\r\n]+)",text[a:b])
        assert len(poses)>=265
        keys=re.findall(r"WILDWOOD_FOREST digest=\w+ trees=\d+ bodies=\d+ outside=\d+ groups=\d+ ids=\w+",text[:a])
        assert len(keys)==1 and "WILDWOOD_FLOOR roots=" in text[:b]
        return poses,keys
    assert match(data)==match(original)
    csv,=(profile/"Saved/Profiling/CSV").glob("*.csv")
    with csv.open(encoding="utf-8-sig") as stream:
        cols,rows,meta=capture(stream)
    assert len(rows)>=1098 and "Input.+key W" in rows[830][0]
    for start in (886,960):
        values={name:[float(row[cols.index(name)]) for row in rows[start-1:1097]]
                for name in ("FrameTime","GameThreadTime","RenderThreadTime","GPUTime")}
        print(label,start,len(values["FrameTime"]),{k:round(summary(v)["p95"],3) for k,v in values.items()},
              "above 16.67",sum(x>1000/60 for x in values["FrameTime"]))


if __name__=="__main__":
    run(*sys.argv[1:])
