"""Fixed specialist worker lease entry; no arbitrary command input."""
import sys
from pathlib import Path
import FoundrySchedulerState as S
import FoundryPortableBeam as P
from Foundry import ROOT
from FoundryNative import external_player
from UnrealLease import run
if __name__=="__main__":
    S.require(len(sys.argv)==3 and all(S.ID.fullmatch(x) for x in sys.argv[1:]),"Exact portable claim/session")
    cid,sid=sys.argv[1:]
    c=S.load(S.claim_path(ROOT,cid))
    S.require(P.specialist(c["routine"]) and c["state"]=="running" and c["stage"]=="test","Exact specialist claim")
    sys.exit(run("core","FoundryPortableBeam-"+sid,2<<30,4<<30,
        [sys.executable,"-B",str(P.HERE/"Tools/FoundryPortableBeam.py"),"execute",cid,sid],wait=0,extra_owner=external_player))
