"""Exact opt-in S02 scope source contract, not native proof."""
from pathlib import Path
import re
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
s=(R/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf8')
a=s.split('HanamiPreview02::Mask ReadPreview02(){',1)[1]
assert 'ApronNamed=bFixtureProfile&&' in a
assert 'CarpetBankNamed=bFixtureProfile&&(ApronNamed||' in a
assert 'if(SurfaceRiparianNamed&&!RetiredExperimental)' in a
assert 'ApronNamed&&Lower==TEXT("studiohanamis02directionalapron")' in a
assert 'Seen.Contains(TEXT("studiohanamis02directionalapron"))!=ApronNamed' in a
assert 'ApronNamed&&K==TEXT("studiohanamis02directionalapron")' in a
assert 'CarpetBankNamed&&(!Seen.Contains(TEXT("studiohanamipreview02physicalpetalmantle"))||(SurfaceRiparianBits&16u)==0)' in a
assert 'if(ApronNamed){' in a
assert 'Lines[7]!=TEXT("ART_CARPET_BANK_APRON_V1")||Lines[8]!=FString::FromInt(int32(SurfaceRiparianBits))||Requested!=GroundGuildCandidate' in a
assert 'else if(CarpetBankNamed)' in a and 'ART_CARPET_BANK_V1' in a
assert 'ART_SURFACE_RIPARIAN_V1' in a and 'SameDLL,Reviewed' in a
assert 'STUDIO_HANAMI_ART_CARPET_BANK_APRON_ADMISSION' in a
for key in ('FixtureOnly','Valued','Optional','Required','SurfaceRiparianOptional','ExactBase'):
    arr=a.split('const TArray<FString> '+key+'={',1)[1].split('};',1)[0]
    assert 'DirectionalApron' not in arr and 'directionalapron' not in arr
opts=re.findall(r'TEXT\("([^"]+)"\)',a.split('const TArray<FString> SurfaceRiparianOptional={',1)[1].split('};',1)[0])
assert len(opts)==5 and opts[4]=='StudioHanamiRiparianNomination'
helper=a.split('bool HanamiPreview02ArtCarpetBankApronScope(){',1)[1].split('namespace {',1)[0]
assert 'HanamiPreview02ArtCarpetBankScope()' in helper and 'StudioHanamiS02DirectionalApron' in helper
assert 'WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBankApron-r01' in helper
assert 'return false;' in helper and '#if WITH_EDITOR && UE_BUILD_DEVELOPMENT' in helper
g=(R/'StudioGroundLifeNative.h').read_text(encoding='utf8')
assert 'Aprons.DirectionalShelter=Aprons.Enabled&&HanamiPreview02ArtCarpetBankApronScope();' in g
assert 'DirectionalShelter=false;' in (R/'StudioHanamiFloorAssembliesNative.h').read_text(encoding='utf8')
assert len('D:/UnwrittenLands/Tests/WayfinderTest-Studio-Review-Preview02-1234-ArtCarpetBankApron-r01')+99<=259
print('S02 exact compact scope source PASS; native/portable evidence pending.')
