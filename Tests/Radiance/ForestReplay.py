"""Feed the exposed scene readings back through the isolated response, never through grading."""
from pathlib import Path
import argparse
from ForestRead import fields
import subprocess


def replay(executable,rows):
    command="\n".join(" ".join(map(str,[int(s["f"]),int(s["reset"]),int(s["valid"]),1/24]+
        [s[k] for k in ("cover","ahead","scene","sunward","day","rain","elevation","ground","centre","dark","open","lit","p90")]))
        for s in rows)
    result=subprocess.run([executable,"replay"],text=True,input=command,check=True,capture_output=True)
    curve={int(k):tuple(map(float,vals)) for k,*vals in (s.split() for s in result.stdout.splitlines())}
    assert len(curve)==len(rows)
    return curve


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("log",type=Path)
    cli.add_argument("--program",type=Path,default=Path("Local/ForestEye.exe"))
    cli.add_argument("--compare",action="store_true")
    args=cli.parse_args()
    text=args.log.read_text(encoding="utf8",errors="replace")
    assert "LogExit: Exiting" in text and "HIGHWOOD_READY revision=1" in text
    rows=list(fields(text,"WOOD_FOREST_EV"))
    assert rows and all(b["f"]==a["f"]+1 or b["reset"] for a,b in zip(rows,rows[1:]))
    curve=replay(args.program.resolve(),rows)
    # A capture can start while the player is still at the front door.
    active=[s for s in rows if s['f']>=930]
    error=max(abs(curve[s['f']][j]-s[k]) for s in active for j,k in enumerate(('base','deep')))
    print("Maximum difference in base or extra EV",round(error,5))
    if args.compare:
        assert error<.002
    for lo,hi in ((950,997),(1080,1230),(1240,1340),(1350,1450),(1520,1580),(1730,1820),(2505,2640),(2650,2740)):
        group=[curve[f] for f in range(lo,hi+1) if f in curve]
        if not group:
            continue
        moves=[sum(v[:2]) for v in group]
        print(lo,hi,"end base,extra","%.3f %.3f"%group[-1][:2],"max extra %.3f"%max(v[1] for v in group),
              "step %.3f"%max((abs(a-b) for a,b in zip(moves,moves[1:])),default=0))
