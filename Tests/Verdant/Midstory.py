"""Match editor-only young tree batches on arrival and return. No timing inference."""
from pathlib import Path
import re
import sys

expected = {
    "Wildwood": (182, 36, 44, "bda509262bc5c533"),
    "Corrie": (145, 36, 40, "fc4cf35578cb3763"),
    "Ridge": (208, 39, 29, "a79cbd693881f0de"),
}


def verify(root, label, place, model):
    data = (root / f"118-{place}Walk{label}.log").read_text(errors="replace")
    assert "LogExit: Exiting." in data and not re.search(
        r"Fatal error|: Error:|Ensure condition|REGION_REJECT|WOODLAND_MIDSTORY ready=0", data)
    start, first, second = data.split("VALLEY_GENESIS recipe=8")
    fir, hemlock, birch, ids = expected[place]
    receipt = (f"WOODLAND_MIDSTORY ready=1 count={fir+hemlock+birch} fir={fir} "
               f"hemlock={hemlock} birch={birch} ids={ids} ")
    for visit in (first, second):
        assert visit.count(receipt) == visit.count("WOODLAND_MIDSTORY ready=") == 1
        assert "WOODLAND_CANOPY complete=1" in visit and "WILDWOOD_REGROWTH proposed=" in visit
    sites = re.findall(r"REGION_PLANT mesh=(\w+) displayed=(\d+) rank=(\w+)", first)
    assert [(mesh, int(n)) for mesh,n,_ in sites] == [
        (f"SM_{model}_{name}", count) for name, count in
        zip(("Steeple","Curtain","Gilded"), (fir,hemlock,birch))]
    eyes = re.findall(r"REGION_EYE digest=\w+ detached=1 xyz=([^\r\n]+)", first)
    assert len(set(eyes)) == len(eyes) == 3
    print(place, model, fir+hemlock+birch, ids, "two visits", *(rank for _,_,rank in sites))
    return eyes, [x[2] for x in sites]


if __name__=="__main__":
    root = Path(sys.argv[1])
    for place in expected:
        base = verify(root,sys.argv[2],place,"Midstory")
        if len(sys.argv)>3:
            assert base == verify(root,sys.argv[3],place,"Layered")
