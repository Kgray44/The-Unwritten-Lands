"""Check default mixed woodland shrub meshes on arrival and after restore."""
import re
import sys
from pathlib import Path

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools"))
from Package import bower_ready


def check(path):
    visits=path.read_text(errors="replace").split("VALLEY_GENESIS recipe=8")[1:]
    assert len(visits)==2
    counts=[]
    for visit in visits:
        assert bower_ready(visit)
        assert not bower_ready(visit+visit)
        for pattern,new in ((r"WOODLAND_BOWER models=4","WOODLAND_BOWER models=0"),
                            (r"SM_Bower_Bluehill","SM_Copse_Bluehill"),
                            (r"SM_Bower_Garnet","SM_Bower_Greywand"),
                            (r"SM_Bower_HazelFan slot=42","SM_Bower_HazelFan slot=20"),
                            (r"SM_Bower_Greywand slot=19 count=\d+","SM_Bower_Greywand slot=19 count=0"),
                            (r"WILDWOOD_COLONY code=521 form=Copse_Bluehill total=\d+","missing")):
            edited,n=re.subn(pattern,new,visit,count=1)
            assert n==1 and not bower_ready(edited),pattern
        counts.append(re.findall(r"WOODLAND_COPSE_MESH .*? count=(\d+)",visit))
    assert counts[0]==counts[1]
    print(path.stem,sum(map(int,counts[0])),"shrubs, both visits and corruption controls PASS")


if __name__=="__main__":
    for place in ("Wildwood","Corrie","Ridge"):
        check(Path(sys.argv[1])/("118-"+place+"Walk"+sys.argv[2]+".log"))
