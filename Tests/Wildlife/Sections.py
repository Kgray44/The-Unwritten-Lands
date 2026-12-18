"""Summarise only audited wildlife work on the game thread."""
import re
import sys
from pathlib import Path

log=Path(sys.argv[1]).read_text(encoding="utf-8",errors="replace")

def read(tag):
    return [{k:float(v) for k,v in re.findall(r"(\w+)=([-\d.]+)",line)}
            for line in log.splitlines() if "WILDS_"+tag+" " in line]

sections=read("SECTIONS")
pulses=read("PULSE")
assert sections and len(sections)==len(read("VIEW"))
assert not any(s in log for s in ("WILDS_ROUTE FAIL","WILDS_ROUTE DEFER","Fatal error:","Assertion failed:"))
times="shape_ms","create_ms","update_ms","other_ms","check_ms"
for row in sections+pulses:
    assert all(row[t]>=0 for t in times)
    assert row["updates"] or not row["update_ms"]
    assert row["newSections"] or not row["create_ms"]
for row in pulses:
    assert abs(sum(row[t] for t in times)-row["surface_ms"])<=.003
    assert row["groups"]==row["newSections"]+row["updates"]
summed=lambda key:sum(row[key] for row in sections)
frames=int(summed("frames"))
assert frames>0 and summed("newSections") and summed("updates")
print(frames,"audited frames, sections created/updated",int(summed("newSections")),int(summed("updates")))
for t in (*times,"component_ms"):
    print(t,"mean per reported frame",round(summed(t)/frames,5))
sensing=read("SENSE")
assert sensing
print("sense visits, mean ms, peak ms, max positions and rays",
      len(sensing),round(sum(a["ms"] for a in sensing)/len(sensing),5),
      *(max(a[k] for a in sensing) for k in ("ms","poses","rays")))
print(len(pulses),"draws >3 ms")
if pulses:
    print("largest pulse",max(pulses,key=lambda row:row["total_ms"]))
print("PASS game-thread surface accounting. No GPU, stall cause or frame rate inferred.")
