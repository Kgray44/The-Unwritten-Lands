"""Guard native purchased rock 008 diagnostic scope; no native acceptance."""
from pathlib import Path
S=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
a=(S/"StudioRiverSmallRockNativeWitness.cpp").read_text(encoding="utf-8")
s=(S/"StudioRiverDryNative.cpp").read_text(encoding="utf-8")
for x in ("S::Seat(Source,Rim,Seat,Visit)","S::Seat(Source,Rim,Pose,Visit)","Out.NativeRimEndpoints==304u","Out.NearSimple==Out.SourceSurface","Out.SimpleEmpty==0","Out.NearComplex==Out.SourceSurface","Out.ComplexEmpty==0","GetComponent()==C","SweepSingleByChannel","Probe->SetCollisionEnabled(ECollisionEnabled::NoCollision);Probe->UnregisterComponent()","!FApp::IsUnattended()","-Small008Witness-"):
    assert x in a,x
for x in ("Approved=false","Rows.Num()!=9","!MatchFile(Seal,Small008Approval::ReceiptSHA1)","!MatchFile(FPaths::ProjectDir()/Row[0],Row[1])","LiveClearance(K,Envelope,LiveNear,LiveCanopy,Near,CanopyPlans,Surface,Terrain,Bounds,Native,Frame,false,Fit.Crest","Small008Attempted=true","persisted=0 release=0"):
    assert x in s,x
assert "SM_smallRock_009.uasset" not in s
print("SMALL008_WITNESS_SOURCE_CONTRACT_PASS")
