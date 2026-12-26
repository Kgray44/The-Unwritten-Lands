"""Exact compact carpet+bank fixture admission source contract; no native claim."""
from pathlib import Path
import re
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
s=(R/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf8')
a=s.split('HanamiPreview02::Mask ReadPreview02(){',1)[1]
assert 'CarpetBankNamed=bFixtureProfile&&' in a
assert 'WayfinderTest-Studio-Review-Preview02-%s-ArtCarpetBank-r01' in a
assert 'if(SurfaceRiparianNamed&&!RetiredExperimental)' in a
assert 'CarpetBankNamed&&Lower==TEXT("studiohanamipreview02physicalpetalmantle")' in a
assert 'CarpetBankNamed&&(!Seen.Contains(TEXT("studiohanamipreview02physicalpetalmantle"))||(SurfaceRiparianBits&16u)==0)' in a
assert 'CarpetBankNamed&&K==TEXT("studiohanamipreview02physicalpetalmantle")' in a
assert 'Lines[7]!=TEXT("ART_CARPET_BANK_V1")||Lines[8]!=FString::FromInt(int32(SurfaceRiparianBits))||Requested!=GroundGuildCandidate' in a
assert 'else if(SurfaceRiparianNamed)' in a and 'ART_SURFACE_RIPARIAN_V1' in a
assert 'if(SurfaceRiparianNamed&&!CarpetBankNamed&&Admitted)' in a
assert 'STUDIO_HANAMI_ART_CARPET_BANK_ADMISSION' in a
assert 'if(!HanamiPreview02ArtSurfaceRiparianScope())return false;' in a
assert 'HanamiPreview02ArtCarpetBankScope()||!CarpetArt' in (R/'StudioHanamiPetalGroundNative.h').read_text(encoding='utf8')
opts=re.findall(r'TEXT\("([^"]+)"\)',a.split('const TArray<FString> SurfaceRiparianOptional={',1)[1].split('};',1)[0])
assert len(opts)==5 and opts[4]=='StudioHanamiRiparianNomination'
# New required switch never becomes a generic fixture option; no owner access.
fixture=a.split('const TArray<FString> FixtureOnly={',1)[1].split('};',1)[0]
assert 'PhysicalPetalMantle' not in fixture
assert 'SameDLL,Reviewed' in a and 'HanamiPreview02::Owner' in a
assert len('D:/UnwrittenLands/Tests/WayfinderTest-Studio-Review-Preview02-1234-ArtCarpetBank-r01')+99<=259
print('Exact carpet+bank source scope PASS; native admission and optical proof pending.')
