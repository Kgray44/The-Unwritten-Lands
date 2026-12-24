"""Source-only private route admission checks. Native execution is separate."""
import argparse
from pathlib import Path
import re
p=argparse.ArgumentParser()
p.add_argument("--require-combined-lantern",action="store_true")
a=p.parse_args()
root=Path(__file__).resolve().parents[2]
source=root/"Source"/"UnwrittenLands"
route=(source/"UI"/"WayfinderCompassCreationReview.cpp").read_text()
assert [int(i) for i in re.findall(r"(?m)^    case (\d+):",route)]==list(range(30))
for part in ("WayfinderTest-Compass-Creation-","FPaths::IsUnderDirectory","FPaths::IsSamePath","GetNetMode()!=NM_Standalone","FApp::IsUnattended","RoutePointerDownEvent","RoutePointerUpEvent","UGameplayStatics::LoadGameFromMemory","TwoSaves()","OriginalIntact()","Create reviewed arrival","Create new island","Try earlier waymark","View journal"):
    assert part in route,part
for direct in ("->CreateCompassIsland(", "->SetPreset(", "->NewIsland(", "->SaveWaymark(", "SaveGameToSlot(", "->Rebuild(", "->Recipe="):
    assert direct not in route,direct
menu=(source/"UI"/"WayfinderCreation.cpp").read_text()
for part in ("ConfirmIslandCreation","ReviewedDraft->HasPreview()","ReviewedDraft->Create(Note,Entered)","OpenIslandCreation","Generate terrain preview"):
    assert part in menu,part
owner=(source/"Waymark.cpp").read_text()
if a.require_combined_lantern:
    start=owner.index("bool AHorizonController::CompassIslandSource")
    end=owner.index("\n}",start)
    assert "Island->LanternComparison" in owner[start:end]
    start=owner.index("const auto* Land=SoloIsland(this);",end)
    end=owner.index("\n}",start)
    assert "Land->LanternComparison" in owner[start:end] and "Record->LanternComparison" in owner[start:end]
print("PASS source-only private creation route checks; native test not run; combined Lantern guard",a.require_combined_lantern)
