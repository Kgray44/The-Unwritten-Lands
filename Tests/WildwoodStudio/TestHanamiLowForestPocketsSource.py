from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
s=(R/'ForestArt.h').read_text(encoding='utf-8');w=(R/'StudioWorld.cpp').read_text(encoding='utf-8');n=(R/'ForestArtNative.cpp').read_text(encoding='utf-8')
assert 'HanamiForestFloorPockets=false' in s and 'if(!M.HanamiForestFloorPockets)' in s
assert 'LowForestApronCap=88,LowForestApronTriangleCap=120000' in s
assert 'LowForestApronPocketIds.push_back(C.Pocket)' in s and 'PhysicalConflict(P,Q)' in s and 'Q.HeightM-Z)<=.025' in s
assert 'FApp::IsUnattended()&&WildwoodStudio::HanamiPreview02GroupedScope()&&FParse::Param(FCommandLine::Get(),TEXT("StudioHanamiForestFloorPockets"))' in w
assert 'Low forest pocket ledger mismatch' in n and 'source_bbox_sum_m2' in n and 'no_cap_change=1 true_rooted=1 optical=0' in n
print('PASS scoped coherent forest low pockets and unchanged contact/caps')
