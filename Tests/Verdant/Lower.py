"""Compare lower branch and maple changes against the identical mixed forest."""
from pathlib import Path
import re
import sys
from Dense import Package


def samples(root, place, label, lower=False, reach=False):
    path=root/f"118-{place}Walk{label}.log"
    source=path.read_text(errors="replace")
    assert "LogExit: Exiting." in source and not re.search(r"Fatal error|: Error:|Ensure condition|REGION_REJECT",source)
    _,first,second=source.split("VALLEY_GENESIS recipe=8")
    name="Scaffold" if reach else "Bankwood"
    identity=None
    for visit in (first,second):
        assert Package.brush_ready(visit) and Package.bower_ready(visit)
        count={"Wildwood":305,"Corrie":55,"Ridge":20}[place]
        assert re.findall(r"WILDWOOD_HILLSIDE mesh=SM_(\w+)_Reach count=(\d+)",visit)==[(name,str(count))]
        assert re.findall(r"WOODLAND_SEATS total=\d+ missing=(\d+)",visit)==["0"]
        # Check the exact replacement first. The existing forest verifier
        # then compares every grant against the unmodified control.
        census=Package.wildwood_receipt(visit.replace("SM_Scaffold_Reach","SM_Bankwood_Reach"),
            litter=True,corrie=place=="Corrie",ridge=place=="Ridge")
        assert census is not None and (identity is None or identity==census)
        identity=census
        expected=[]
        total=0
        names=("CandleFir","ShadeFir","BowHemlock","LayerHemlock")
        for band,slots in (("YOUNG",(21,22,23,24)),("COLONY",(33,37,38,39))):
            for code,(model,slot) in enumerate(zip(names,slots),441):
                n,=re.findall(rf"WILDWOOD_{band} code={code} form=Underspray_{model} total=(\d+) class=1\b",visit)
                if code in (441,443):
                    total+=int(n)
                if lower:
                    kind="LowCrown" if code in (441,443) else "Underspray"
                    expected.append((str(code),f"SM_{kind}_{model}",str(slot),n))
        actual=re.findall(r"WOODLAND_LOWER code=(\d+) mesh=(\w+) slot=(\d+) count=(\d+)",visit)
        assert sorted(actual)==sorted(expected)
    sites=re.findall(r"REGION_PLANT mesh=SM_(\w+) displayed=(\d+) rank=(\w+)",first)
    model="LowCrown" if lower else "Underspray"
    assert [s[0] for s in sites]==[model+"_CandleFir",model+"_BowHemlock","Underspray_ShadeFir"]
    eyes=re.findall(r"REGION_EYE digest=\w+ detached=1 xyz=([^\r\n]+)",first)
    assert len(set(eyes))==len(eyes)==3
    print(place,label,total,"eligible fir and hemlock",count,"slope maple",*(s[2] for s in sites))
    return identity,eyes,[s[1:] for s in sites]


if __name__=="__main__":
    root=Path(sys.argv[1])
    place=sys.argv[2]
    baseline=samples(root,place,sys.argv[3])
    assert baseline==samples(root,place,sys.argv[4],lower=True)
    if len(sys.argv)>5:
        assert baseline==samples(root,place,sys.argv[5],reach=True)
