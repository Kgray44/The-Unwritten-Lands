"""Compare re-entry peaks and the resident ground-cover census across K/N/F5 walks."""
from pathlib import Path
import sys
import re

from CoveDetail import capture
from Cove import woodland_ready


def read(log):
    text=log.read_text(errors="replace")
    assert "LogExit: Exiting." in text and ": Error:" not in text
    before,opening,restored=text.split("VALLEY_GENESIS recipe=8")
    corrie="CorrieWalk" in log.stem
    assert woodland_ready(opening,corrie=corrie) and woodland_ready(restored,corrie=corrie)
    digest,snapshot=("996ef6ce","620447cf45bbd9c4") if corrie else ("845b1ddb","f369b846551a948a")
    trigger='CsvExecCommand : Input.+key B" [Frame 1690]'
    if not opening.count(trigger):  # Older runs used B.
        trigger=trigger.replace('key B','key F5')
    assert opening.count(trigger)==1
    waits=re.findall(r"WILDWOOD_RETURN resident=(\d) wait_ms=([.\d]+)",opening.split(trigger)[1])
    assert len(waits)<=1 and "WILDWOOD_RETURN" not in restored
    (world,x,y),=re.findall(rf"VALLEY_RETURN action=visited version=8 id=(\w+) digest={digest} x=([\d.]+) y=([\d.]+)",restored)
    assert f"action=saved version=8 id={world} digest={digest} x={x} y={y}" in opening
    cost,=re.findall(r"WILDWOOD_FOREST .*?assets_ms=([.\d]+)",restored)
    draft=re.findall(r"WILDWOOD_DRAFT ready=(\d) elapsed_ms=([.\d]+)",opening.split(trigger)[1])
    if "WILDWOOD_ENTRY" in before:
        assert before.count("WILDWOOD_ENTRY requested=1")==before.count("WILDWOOD_ENTRY ready=1 ")==1
        assert before.count("WILDWOOD_DRAFT consumed=")==1 and "WILDWOOD_DRAFT consumed="+digest in before
        assert "WILDWOOD_ENTRY" not in opening+restored
    if draft or "WILDWOOD_DRAFT" in opening:
        assert len(draft)==1 and draft[0][0]=="1" and waits and waits[0][0]=="1"
        assert (opening+restored).count("WILDWOOD_DRAFT consumed=")==1 and f"WILDWOOD_DRAFT consumed={digest}" in opening.split(trigger)[1]
    (generation,)=re.findall(rf"^ digest={digest} nodes=66049 generation_ms=([.\d]+)",restored)
    (construction,)=re.findall(rf"GENESIS_ISLAND digest={digest} vertices=66049 .*?total_ms=([.\d]+)",restored)
    tiles={}
    for part in (opening,restored):
        rows=re.findall(rf"WILDWOOD_SWARD tile=([/\d-]+) snapshot={snapshot} sampled=(\d+) kept=(\d+)",part)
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
    entry=[float(row[header.index("FrameTime")]) for row in frames[289:410]]
    delay=re.findall(r"WILDWOOD_ENTRY ready=1 elapsed_ms=([.\d]+)",before)
    original,=re.findall(rf"^ digest={digest} nodes=66049 generation_ms=([.\d]+)",opening)
    print(log.stem,"entry draft wall ms",delay,"game generation",original,"peak",max(entry),
          "frames >33ms",sum(t>33.33 for t in entry))
    print(log.stem,"prefetch wall ms",draft,"generation ms",generation,"island ms",construction)
    print("sim wait",waits,"assets ms",cost,"peak ms",max(times),"frames >33ms",sum(t>33.33 for t in times),"tiles",len(tiles))
    return digest,x,y,tiles


if __name__=="__main__":
    reference=read(Path(sys.argv[1]))
    for other in sys.argv[2:]:
        assert read(Path(other))==reference
