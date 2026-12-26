"""Source-only owner gating checks. No activation, native or visual proof."""
from pathlib import Path
import re
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
read=lambda f:(R/f).read_text(encoding='utf8')
n=read('StudioHanamiPreview02Native.cpp')
h=read('StudioHanamiPreview02Native.h')
assert 'Approved=false' in n and 'Recipe[]=TEXT("")' in n
assert '!HanamiPreview05Private::Approved' in n and 'TEXT("ART-SURFACE-RIPARIAN-V1")' in n
assert 'FixtureResultSHA256,64' in n and 'FixtureLogSHA256,64' in n
assert 'a97c37ba36381a1f56081a39acf8cc5aede3aad5830402c47af4e0f4302c9402' in n
assert 'FPaths::IsSamePath(Project,Root/TEXT("HanamiPrivatePreview05Runtime")' in n
assert 'HanamiPreview05Requested())return HanamiPreview05Owner()?GroundGuildCandidate:Off' in n
owner=n.split('bool ReadPreview05Owner(){',1)[1].split('HanamiPreview02::Mask ReadPreview02()',1)[0]
allowlist=owner.split('const TArray<FString> Required=',1)[1].split('TArray<FString> Tokens',1)[0]
for forbidden in ('unattended','RenderOffscreen','StudioHanamiPreview02Grouped','StudioHanamiWildGrass','StudioHanamiPreview02SedimentContour','StudioHanamiPreview02ForestSoilMicrorelief'):
    assert ('TEXT("'+forbidden+'")') not in allowlist
assert 'if(!HanamiPreview05Requested())return FParse::Param(FCommandLine::Get(),Exact)' in h
assert 'if(!HanamiPreview05Owner())return false' in h
for fn in ('SedimentContour','ForestSoilMicrorelief','PhysicalMicroClasts','TerrainGeomorphology','HumanLandforms','BankCutbanks','StockCanopyCamera','NaturalDryLandforms','PetalDepositUndercoat','CrownFallUndercoat','ArtOverhaul','FloorAssemblies'):
    assert 'HanamiPreview05Owner()||' in h.split('inline bool HanamiPreview02'+fn+'(){',1)[1].split('}',1)[0]
for fn in ('GroupedScope','EyePair','SurveyScope','ShoreMorphology'):
    assert 'HanamiPreview05Owner()' not in h.split('inline bool HanamiPreview02'+fn+'(){',1)[1].split('}',1)[0]
for f,flags in {'StudioWildGrassNative.cpp':('StudioHanamiWildGrassLowSward','StudioHanamiWildGrassTallOpenStock','StudioHanamiPNConnectedInfill','StudioHanamiWildGrassFar'),'StudioHanamiDetachedPetalsNative.cpp':('StudioHanamiPreview02CrownAirFresh','StudioHanamiPreview02CrownAirCurtain'),'StudioRiverDryNative.cpp':('StudioHanamiPreview02SedimentContour','StudioHanamiShoreDepositBands'),'StudioWorld.cpp':('StudioHanamiPreview02LivingMeadowContinuity','StudioHanamiPreview02ArtCoherentOpenSubstrate')}.items():
    t=read(f)
    for flag in flags:assert 'HanamiOwnerProductionFlag(TEXT("'+flag+'"))' in t
assert 'HanamiPreview05Owner()&&Digest!=WildwoodStudio::HanamiPreview05ExpectedGeometry()' in read('StudioWorld.cpp')
assert 'HanamiPreview04Owner()&&Digest!=0xef95cfb9u' in read('StudioWorld.cpp')
assert 'STUDIO_HANAMI_PREVIEW05_LIVE_LIGHT_RELEASE' in read('StudioLightingStudy.cpp')
assert 'HanamiPreview05Owner())return ArtLocalScope(World,Authority)' in read('StudioSurfaceWindNative.h')
# New fixed approved optional recipe, never extra raw fixture switches.
assert 'OptionalSurfaceMask=0' in n and 'OptionalSurfaceMask!=31u' in n
assert '83bf7087778001665674c9f37f0c4f276c982088' in n
for f,flags in {'StudioWildGrassNative.cpp':('StudioHanamiPNFineEcotone','StudioHanamiPNBroadRosettes'),'StudioHanamiDetachedPetalsNative.cpp':('StudioHanamiPreview02CrownAirPlume',),'StudioWorld.cpp':('StudioHanamiPreview02VertexLivingMeadow','StudioHanamiRiparianNomination')}.items():
    for flag in flags:
        assert 'HanamiOwnerProductionFlag(TEXT("'+flag+'"))' in read(f)
        assert 'Name==TEXT("'+flag+'")' in h
        assert 'TEXT("'+flag+'")' not in allowlist
assert 'HanamiPreview02ArtSurfaceRiparianScope())&&' in read('StudioWorld.cpp')
assert 'STUDIO_HANAMI_OWNER05_RIPARIAN_NOMINATION' in read('StudioWorld.cpp')
assert 'HanamiPreview02ArtSurfaceRiparianScope()||!Run.Crowns.HanamiRiparianNomination' in read('StudioWorld.cpp')
# Native expression balancing of newly edited one-line predicates.
for f in ('StudioHanamiPreview02Native.h','StudioWildGrassNative.cpp','StudioHanamiDetachedPetalsNative.cpp','StudioRiverDryNative.cpp','StudioHanamiPetalGroundNative.h','StudioHanamiArtWater.h'):
    for l in read(f).splitlines():
        if 'HanamiPreview05Owner()' not in l or not l.rstrip().endswith(('return false;','return nullptr;','}')):continue
        q=re.sub(r'"[^"]*"','',l)
        assert q.count('(')==q.count(')'),(f,l)
print("Owner05 ArtSurfaceRiparian fail-closed source contract PASS; actual native, reviewed decision, source parity and playable smoke still pending.")
