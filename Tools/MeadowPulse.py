"""Read settled grass visibility intervals from a dedicated Companion PIE log."""
import math
from pathlib import Path
import re
import sys

from FrameAudit import capture,summary


def intervals(log, count):
    # Engine log frame markers wrap at 1000. Only admit a single capture
    # shorter than one wrap and verify the reported CSV frame count.
    def marker(pattern):
        values=re.findall(r"\[ *(\d+)\]LogCsvProfiler: Display: "+pattern,log)
        if len(values)!=1:
            raise ValueError("Expected one "+pattern)
        return int(values[0])
    start=marker("Capture Starting")
    end=marker("Capture Ending")
    if count>=1000 or (end-start)%1000!=count:
        raise ValueError("Frame count mismatch")
    markers=re.findall(r"\[ *(\d+)\]LogPython: GENESIS_MEADOW_PULSE age=[\d.]+ visible=(\d) batches=(\d+) patches=(\d+)",log)
    order="1010" if "-ReverseMeadow" in log else "0101"
    if [m[1] for m in markers]!=list(order) or len({m[2:] for m in markers})!=1:
        raise ValueError("Missing pulse or changed meadow")
    if ("-SteadyMeadow" in log or order=="1010") and "GENESIS_MEADOW_STEADY PASS" not in log:
        raise ValueError("Missing steady wind or restoration")
    edges=[(int(m[0])-start)%1000 for m in markers]+[count]
    if any(b-a<=20 for a,b in zip(edges,edges[1:])):
        raise ValueError("Insufficient samples between changes")
    return [(order[i]=="1",a+8,b-5) for i,(a,b) in enumerate(zip(edges,edges[1:]))]


def measure(log_path):
    log=log_path.read_text(encoding="utf-8",errors="replace")
    if "GENESIS_PAIR PASS" not in log or "GENESIS_PAIR FAIL" in log:
        raise ValueError("Need a completed paired test")
    name,=re.findall(r"Writing CSV to file : .*?/(Profile\(\d+_\d+\)\.csv)",log)
    with (Path(__file__).resolve().parents[1]/"Saved/Profiling/CSV"/name).open(encoding="utf-8-sig") as f:
        header,rows,context=capture(f)
    if "CoastShots" in context["flags"] or "PairAudit" not in context["flags"]:
        raise ValueError("Unexpected timing route")
    print(name,"median/p95 ms. Hidden phases are diagnostic only.")
    for visible,start,end in intervals(log,len(rows)):
        print("visible" if visible else "hidden",start,end,end-start)
        for key in ("FrameTime","GPUTime","Exclusive/GameThread/EventWait",
                    "Exclusive/RenderThread/EventWait","GPU/Basepass"):
            index=header.index(key)
            values=[float(r[index]) for r in rows[start:end]]
            if not all(math.isfinite(v) and v>=0. for v in values):
                raise ValueError("Malformed "+key)
            result=summary(values)
            print(key,round(result["median"],3),round(result["p95"],3))


if __name__=="__main__":
    measure(Path(sys.argv[1]))
