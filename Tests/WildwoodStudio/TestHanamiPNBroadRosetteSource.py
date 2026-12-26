from pathlib import Path
R=Path(__file__).resolve().parents[2];base=R/'Source/UnwrittenLands/WildwoodStudio'; cpp=(base/'StudioWildGrassNative.cpp').read_text();plan=(base/'HanamiPNBroadRosettePlan.h').read_text();private=(base/'PNBroadRosetteSources.h').read_text()
assert 'NativeRootOpticalPassed=false,ExactSharedWindGraph=false' in private and 'SealCount=0,QualifiedVariantMask=0' in private and not (base/'StudioPNBroadRosettePrivate.h').exists()
assert 'ApprovedMask!=1&&ApprovedMask!=3' in cpp and 'ApprovedMask==1?14u:18u' in cpp and 'RB::SealCount!=ExactClosureCount' in cpp and 'StudioPNBroadRosetteTrialReceipt.json' in cpp and 'StudioHanamiPNBroadRosettes=' in cpp and 'HanamiPreview02ArtOverhaul()' in cpp
assert cpp.index('auto Plan=W::Build(')<cpp.index('BR::Append(')<cpp.index('const auto Extra=PN::BuildInfill(')
assert 'const bool ShadePriority=Broad&&Plan.OpenAreaEligibleCells<=12' in cpp and 'ShadePriority?*All:*Data' in cpp and 'const bool Broad=S.BroadRosettes&&Near&&!FarJob' in cpp
assert 'S.IsBroad(Seat.SourceIndex)' in cpp and 'Below>(Broad?1.5:3.5)' in cpp and 'StudioPNBroadRosette' in cpp and 'source_projection_not_union=1' in cpp
assert 'S.ConnectedInfill&&!S.PNWind.Advance(Wind' in cpp and cpp.count('PNWind.Begin(')==1 and cpp.count('PNWind.End()')==1
assert 'const bool Two=All.size()-Start==2' in plan and 'const unsigned Variant=!Two||' in plan
assert 'W::Spend(Next,SharedLimit,S)' in plan and 'MaxUnits=88,MaxRootPairs=1056,MaxTriangles=25080' in plan and 'Occupied.Clears(Roots)' in plan
assert 'H.WaterDepthM<=.001' in plan and 'H.Exposure<=.58' in plan and 'H.Biome.HanamiFloor>.35' in plan and 'Parent(X,Y)' in plan
assert 'Optical' in cpp and 'actual_registered=1 optical=0' in cpp
print('PN broad rosette private source scope, shared budget, physical trace, wind owner and priority source checks passed')
