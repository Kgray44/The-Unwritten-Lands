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
        assert Package.maple_ready(visit,place)==reach
        assert Package.lower_ready(visit)==lower
        if reach:
            assert not Package.maple_ready(visit.replace("SM_Scaffold_Reach","SM_Bankwood_Reach"),place)
            assert not Package.maple_ready(visit.replace("SM_Scaffold_Reach count=","SM_Scaffold_Reach count=1"),place)
        if lower:
            assert not Package.lower_ready(visit+visit)
            for model in ("LowCrown_CandleFir","Underspray_ShadeFir","LowCrown_BowHemlock","Underspray_LayerHemlock"):
                changed,n=re.subn("mesh=SM_"+model+" slot=", "mesh=SM_Incorrect slot=",visit)
                assert n==2 and not Package.lower_ready(changed)
            for pattern,value in ((r"slot=38 count=\d+","slot=38 count=0"),
                                  (r"slot=21 count=","slot=33 count=")):
                changed,n=re.subn(pattern,value,visit)
                assert n==1 and not Package.lower_ready(changed)
        census=Package.wildwood_receipt(visit,litter=True,corrie=place=="Corrie",ridge=place=="Ridge")
        assert census and (identity is None or identity==census)
        identity=census
        total=sum(int(v) for v in re.findall(
            r"WILDWOOD_(?:YOUNG|COLONY) code=44[13] form=Underspray_\w+ total=(\d+) class=1",visit))
    sites=re.findall(r"REGION_PLANT mesh=SM_(\w+) displayed=(\d+) rank=(\w+)",first)
    model="LowCrown" if lower else "Underspray"
    assert [s[0] for s in sites]==[model+"_CandleFir",model+"_BowHemlock","Underspray_ShadeFir"]
    eyes=re.findall(r"REGION_EYE digest=\w+ detached=1 xyz=([^\r\n]+)",first)
    assert len(set(eyes))==len(eyes)==3
    print(place,label,total,"eligible fir and hemlock",count,"slope maple",*(s[2] for s in sites))
    return identity,eyes,[s[1:] for s in sites]


if __name__=="__main__":
    root=Path(sys.argv[1])
    if sys.argv[2]=="--combined":
        for place in Package.MIXED_STANDS:
            current=samples(root,place,sys.argv[3],lower=True,reach=True)
            if place=="Wildwood":
                assert current==samples(root,place,sys.argv[4])
        sys.exit(0)
    place=sys.argv[2]
    baseline=samples(root,place,sys.argv[3])
    assert baseline==samples(root,place,sys.argv[4],lower=True)
    if len(sys.argv)>5:
        assert baseline==samples(root,place,sys.argv[5],reach=True)
