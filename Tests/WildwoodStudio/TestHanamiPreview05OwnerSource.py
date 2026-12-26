"""Source guards only; actual approval, native play and visual review are separate."""
from pathlib import Path
R=Path(__file__).resolve().parents[2];B=R/'Source/UnwrittenLands/WildwoodStudio';UI=R/'Source/UnwrittenLands/UI'
def run():
 n=(B/'StudioHanamiPreview02Native.cpp').read_text(encoding="utf-8");h=(B/'StudioHanamiPreview02Native.h').read_text(encoding="utf-8");c=(B/'StudioHanamiPreview02Contract.h').read_text(encoding="utf-8");route=(B/'StudioRoute.h').read_text(encoding="utf-8");world=(B/'StudioWorld.cpp').read_text(encoding="utf-8");grass=(B/'StudioWildGrassNative.cpp').read_text(encoding="utf-8");atlas=(B/'StudioSharedSwardNative.cpp').read_text(encoding="utf-8");light=(B/'StudioLightingStudy.cpp').read_text(encoding="utf-8");menu=(UI/'WayfinderMenu.cpp').read_text(encoding="utf-8");petals=(B/'StudioHanamiPetalGroundNative.h').read_text(encoding="utf-8");air=(B/'StudioHanamiDetachedPetalsNative.cpp').read_text(encoding="utf-8")
 owner=n[n.index('bool ReadPreview05Owner(){'):n.index('HanamiPreview02::Mask ReadPreview02(){')]
 assert 'DecisionSHA1[]=TEXT("")' in n and 'GeometryDigest=0' in n and 'BrackenD=false' in n
 assert 'HanamiPrivatePreview05Runtime' in owner and 'Hanami-PrivatePreview05-Owner' in owner and 'HanamiPreview05-reviewed-research.json' in owner and 'frozen_copy_and_material_identity' in owner and '7f035aa99db23adb58e04ef4e3266166f0013d27' in owner
 assert 'FApp::IsUnattended()' in owner and 'owner_switch_scope' in owner and 'module_identity' in owner and 'private_review_missing' in owner and 'GeometryDigest' in owner
 assert 'r.Profile==Owner05' in c and '!r.Unattended&&r.Requested==GroundGuildCandidate&&r.ActualReviewed' in c
 assert 'return HanamiPreview05Owner()||(FApp::IsUnattended()' in h and 'HanamiPreview05Owner()||(HanamiPreview02RichVisual()' in h
 assert 'HanamiPreview02SoilMantle(){return HanamiPreview05Owner()||' in h and 'HanamiPreview02FloorAssemblies(){return HanamiPreview05Owner()||' in h and 'HanamiPreview02ShoreMorphology(){return !HanamiPreview05Owner()&&' in h
 assert 'Next->SettledPrefix=HanamiPreview05Owner()||' in grass and 'FullerRequested(){return HanamiPreview05Owner()||' in air and 'S.Fuller&&(!HanamiPreview05Owner()||HanamiPreview05Smoke())' in air
 assert 'settled_grass=1' in owner and 'floor_assemblies=1' in owner and 'fuller_air=1' in owner and 'soil_mantle=1 optional_shore_morphology=0' in owner
 assert 'World->URL.HasOption(HanamiPreview05Option)' in route and 'if(World->URL.HasOption(HanamiPreview05Option))return false;' in route and 'HanamiPreview05Option:HanamiPreview04Owner()' in route
 assert 'HanamiPreview05ExpectedGeometry()' in world and 'STUDIO_HANAMI_PREVIEW05_OWNER_GEOMETRY_HOLD' in world and 'STUDIO_HANAMI_PREVIEW04_OWNER_GEOMETRY_HOLD' in world
 assert 'HanamiPreview05Owner()' in grass and 'StudioVendorGrassTallTrialReceipt.json' in grass and 'const bool Owner04=HanamiPreview04Owner();' in atlas and 'HanamiPreview05Owner()' not in atlas
 assert 'HanamiReviewedOwnerSmoke()' in light and 'Owner04Live&&!HanamiPreview05Owner()' in light and 'HanamiPreview05Owner()' in petals and 'HanamiPreview05Owner()' in air
 assert 'Hanami - Rosewater art feedback preview 05' in menu and 'HanamiReviewedOwner()?TEXT("Hanami")' in menu
 launch=(R/'Tools/WildwoodStudio/PlayHanamiResearchPreview05.py').read_text(encoding="utf-8")
 assert '-StudioHanamiPreview05' in launch and '-StudioHanamiPreview02ArtOverhaul' not in launch and 'Saved/StudioHanamiWholeFloorHeight16.raw' in launch and 'StudioVendorGrassTallTrialReceipt.json' in launch
 compass=(R/'Source/UnwrittenLands/CompassNative/NativeSettings.cpp').read_text(encoding="utf-8")
 assert 'HanamiPreview05Smoke()&&(G==Group::Vario||G==Group::VarioAudio)' in compass and 'COMPASS_OWNER05_VARIO_WRITE' in compass
 assert not (B/'StudioHanamiPreview05OwnerPrivate.h').exists()
 print('PASS owner05 source-only exact separate attended no-save scope, no marker/activation')
if __name__=='__main__':run()
