"""Replay completed Wildwood receipts and exercise crossed platform negatives."""
from pathlib import Path
import sys
import re
from Cove import woodland_ready, wildwood_receipt


def read(log,windows):
    corrie="Corrie" in log.stem
    parents,ids=(1008,"b87cdc07da1d1bcb") if corrie else (1608,"6911f098e9386a2b")
    def ready(raw,windows=windows):
        return woodland_ready(raw,windows=windows,corrie=corrie)
    data=log.read_text(errors="replace")
    assert "LogExit: Exiting." in data
    assert not re.search(r"Fatal error|Ensure condition|Failed to compile Material|: Error:",data)
    visits=data.split("VALLEY_GENESIS recipe=8")[1:]
    assert len(visits)==(1 if windows else 2)
    for raw in visits:
        visit=raw.split("CsvExecCommand : Input.+key N",1)[0]
        assert wildwood_receipt(visit,litter=True,corrie=corrie)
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
        read(path,path.stem.endswith(("-WildwoodSmoke","-CorrieSmoke")))
