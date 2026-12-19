"""Replay completed Wildwood receipts and exercise crossed platform negatives."""
from pathlib import Path
import sys
import re
from Cove import moss_ready, woodland_ready, wildwood_receipt


def read(log,windows):
    corrie="Corrie" in log.stem
    ridge="Ridge" in log.stem
    parents,ids=(1008,"b87cdc07da1d1bcb") if corrie else (1608,"6911f098e9386a2b")
    if ridge:
        assert not corrie
        parents,ids=1446,"128116e085d8e493"
    def ready(raw,windows=windows):
        return woodland_ready(raw,windows=windows,corrie=corrie,ridge=ridge)
    data=log.read_text(errors="replace")
    assert "LogExit: Exiting." in data
    assert not re.search(r"Fatal error|Ensure condition|Failed to compile Material|: Error:",data)
    visits=data.split("VALLEY_GENESIS recipe=8")[1:]
    assert len(visits)==(1 if windows else 2)
    for raw in visits:
        visit=raw.split("CsvExecCommand : Input.+key N",1)[0]
        assert wildwood_receipt(visit,litter=True,corrie=corrie,windows=windows,ridge=ridge)
        if ridge:
            assert not wildwood_receipt(visit,litter=True,windows=windows)
            for original in ("digest=cdc194a5", "producer=54530116", "prefix=100", "ids=2f034c04d7e7e877",
                             "WILDWOOD_LITTER building=1", "slot=1 mesh=SM_SpruceFlush_Drawn"):
                assert original in visit and not wildwood_receipt(visit.replace(original,"wrong"),
                    litter=True,windows=windows,ridge=True),original
            assert not wildwood_receipt(visit+" CORRIE_RELIEF",litter=True,windows=windows,ridge=True)
        else:
            assert not wildwood_receipt(visit,litter=True,windows=windows,ridge=True)
        if corrie:
            assert not wildwood_receipt(visit,litter=True,corrie=True,windows=not windows)
            for before,after in (("0.51469","0.51468"),("0.514687362","0.514678275")):
                if not windows:
                    before,after=after,before
                label="outlet=" if len(before)>8 else "rate_m3_s="
                assert not wildwood_receipt(visit.replace(label+before,label+after),litter=True,corrie=True,windows=windows)
        if " moss=" in visit.split("WILDWOOD_VALE forms=",1)[-1].splitlines()[0]:
            assert moss_ready(visit,corrie=corrie,ridge=ridge) and not moss_ready(visit,corrie=not corrie)
            latest=bool(re.search(r"WILDWOOD_DISPLAY generation=[45]\b",visit))
            if "WILDWOOD_DISPLAY generation=5" in visit:
                assert not ready(visit.replace("generation=5","generation=4"))
                assert not ready(visit+" WILDWOOD_EXTRA unavailable=SM_Underspray_CandleFir")
                for marker in ("WILDWOOD_EXTRA layer=Juvenile proposed=", " form=Underspray_",
                               "Underspray_ShadeFir total=", "WILDWOOD_YOUNG code=443 ", "WILDWOOD_YOUNG code=444 "):
                    assert marker in visit and not ready(visit.replace(marker,"invalid",1)),marker
                assert not ready(re.sub(r"(WILDWOOD_EXTRA layer=Juvenile .*? ids=)[0-9a-f]{16}",r"\g<1>0000000000000000",visit))
                assert not ready(re.sub(r"(form=Underspray_\w+ total=\d+ class=)1",r"\g<1>0",visit))
            if latest:
                assert not ready(visit.replace("combined=1","combined=0"))
                assert not ready(visit.replace("MI_Mulch","MI_Swale"))
            if latest or "WILDWOOD_DISPLAY generation=3" in visit:
                for needle in ("SM_SpruceFlush_Spire","SM_SpruceFlush_Drawn","SM_SpruceFlush_Relay",
                               "material=MI_Mulch " if latest else "material=MI_Swale ", "SM_Lowbush_WhortleFull", "berries=1"):
                    assert needle in visit and not ready(visit.replace(needle,"missing"))
                assert not ready(re.sub("generation=[45]","generation=3",visit) if latest else visit.replace("generation=3","generation=4"))
                assert not ready(visit+" WILDWOOD_CROWNS slot=0 mesh=SM_SpruceFlush_Spire count=270")
            for marker in ("moss=1 berries=","WILDWOOD_LOWBUSH mesh=SM_Lowbush_FeatherMat","WILDWOOD_TREAD cushions="):
                assert not moss_ready(visit.replace(marker,"",1),corrie=corrie)
            assert not moss_ready(visit+" WILDWOOD_LOWBUSH mesh=SM_Lowbush_Whortle count=1887 prefix=120 class=1",corrie=corrie)
        assert ready(visit) and not woodland_ready(visit,windows=windows,corrie=not corrie)
        assert not ready(visit,windows=not windows)
        for marker in ("WILDWOOD_CANOPY parents=", "WILDWOOD_LITTER building=", "WILDWOOD_LITTER bound=",
                       "WILDWOOD_YOUNG code=401 ", "WILDWOOD_YOUNG code=524 ", "WILDWOOD_ART approved=",
                       "WILDWOOD_TREAD cushions=", "WILDWOOD_SCARPS accepted=", "WILDWOOD_REGROWTH proposed=",
                       "WILDWOOD_COPSE proposed=", "ids="+ids):
            assert marker in visit and not ready(visit.replace(marker,"",1)),marker
        assert not ready(visit+" WILDWOOD_REGROWTH fallback=prior")
        snap,=re.findall(rf"WILDWOOD_CANOPY parents={parents} snapshot=(\w+)",visit)
        print("PASS",log.stem,snap,"Windows" if windows else "editor")


if __name__=="__main__":
    for path in map(Path,sys.argv[1:]):
        read(path,path.stem.endswith(("-WildwoodSmoke","-CorrieSmoke","-RidgeSmoke")))
