"""Verify two visits and deliberate damage to native woodland receipts."""
import re
import sys
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
import Package


def check(path,place):
    data=path.read_text(errors="replace")
    regions=data.split("VALLEY_GENESIS recipe=8")[1:]
    assert len(regions)==2
    options=dict(corrie=place=="Corrie",ridge=place=="Ridge",litter=True)
    prior=None
    for raw in regions:
        visit=raw.split("CsvExecCommand : Input.+key N",1)[0]
        result=Package.wildwood_receipt(visit,**options)
        assert result and (prior is None or prior==result)
        prior=result
        for pattern in (r"WILDWOOD_BELT version=[12]",r"WILDWOOD_HILLSIDE mesh=\w+",r"WILDS_UNDERSTORY digest=\w+",
                        r"WILDWOOD_LITTER building=1 digest=\w+ snapshot=\w+",r"WILDWOOD_BRAKES proposed=\d+",
                        r"WILDWOOD_DRIFTS proposed=\d+",r"WILDWOOD_COPSE proposed=\d+",r"WILDWOOD_WIND flex=1",
                        r"WILDWOOD_CROWNS slot=1",r"Underspray_CandleFir",r"SM_Lowbush_WhortleFull",
                        r"WILDWOOD_FIELDS samples=\d+",r"WILDWOOD_SCARPS accepted=\d+"):
            corrupt,count=re.subn(pattern,"missing",visit,count=1)
            assert count==1 and Package.wildwood_receipt(corrupt,**options) is None,pattern
        assert Package.wildwood_receipt(visit,windows=True,**options) is None
    print(place,"both native visits and rejection controls PASS")


if __name__=="__main__":
    for name in Package.BELTS:
        check(Path(sys.argv[1])/("118-"+name+"Walk"+sys.argv[2]+".log"),name)
