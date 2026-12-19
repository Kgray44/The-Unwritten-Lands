"""Compare re-entry peaks and the resident ground-cover census across K/N/B walks."""
from pathlib import Path
import sys
import re

from CoveDetail import capture
from Cove import woodland_ready


def read(log):
    text=log.read_text(errors="replace")
    assert "LogExit: Exiting." in text and ": Error:" not in text
    _,opening,restored=text.split("VALLEY_GENESIS recipe=8")
    assert woodland_ready(opening) and woodland_ready(restored)
    trigger='CsvExecCommand : Input.+key B" [Frame 1690]'
    assert opening.count(trigger)==1
    waits=re.findall(r"WILDWOOD_RETURN resident=(\d) wait_ms=([.\d]+)",opening.split(trigger)[1])
    assert len(waits)<=1 and "WILDWOOD_RETURN" not in restored
    (world,x,y),=re.findall(r"VALLEY_RETURN action=visited version=8 id=(\w+) digest=845b1ddb x=([\d.]+) y=([\d.]+)",restored)
    assert f"action=saved version=8 id={world} digest=845b1ddb x={x} y={y}" in opening
    cost,=re.findall(r"WILDWOOD_FOREST .*?assets_ms=([.\d]+)",restored)
    tiles={}
    for part in (opening,restored):
        rows=re.findall(r"WILDWOOD_SWARD tile=([/\d-]+) snapshot=f369b846551a948a sampled=(\d+) kept=(\d+)",part)
        assert rows
        for tile,n,k in rows:
            assert tiles.setdefault(tile,(n,k))==(n,k)
    saved=log.parents[1]/"Tests"/("BookRoute-"+log.stem)/"Saved"
    profile,=(saved/"Profiling/CSV").glob("*.csv")
    with profile.open(encoding="utf-8-sig") as stream:
        header,frames,_=capture(stream)
    assert trigger.split('"')[0] in frames[1689][0]
    times=[float(row[header.index("FrameTime")]) for row in frames[1688:2065]]
    assert len(times)==377
    print(log.stem,"wait",waits,"assets ms",cost,"peak ms",max(times),"frames >33ms",sum(t>33.33 for t in times),"tiles",len(tiles))
    return x,y,tiles


if __name__=="__main__":
    reference=read(Path(sys.argv[1]))
    for other in sys.argv[2:]:
        assert read(Path(other))==reference
