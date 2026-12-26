"""Static exact compact fixture alias source contract; no native or visual claim."""
import re
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
S=R/'WildwoodStudio'
read=lambda f:(S/f).read_text(encoding='utf8')
t=read('StudioHanamiPreview02Native.cpp')
a=t.split('HanamiPreview02::Mask ReadPreview02(){',1)[1]
assert 'SurfaceRiparianOptional' not in t.split('HanamiPreview02::Mask ReadPreview02(){',1)[0]
assert 'SurfaceRiparianNamed=bFixtureProfile&&' in a and 'if(SurfaceRiparianNamed&&!RetiredExperimental)' in a
assert 'WayfinderTest-Studio-Review-Preview02-%s-ArtSurfaceRiparian-r01' in a
assert 'ForestSoilNamed=SurfaceRiparianNamed||' in a
base=re.findall(r'TEXT\("([^"]+)"\)',a.split('const TArray<FString> ExactBase={',1)[1].split('};',1)[0])
assert len(base)==len(set(base))==84
assert set(base)==set('abslog forceres game nosound nosplash renderoffscreen resx resy savetouserdir studiobiomepopulationtrial studiocc0production studiogroundfootprintwitness studiogroundlifewitness studiohanamiframeattribution studiohanamioutercanopylodstudy studiohanamioutercanopystock studiohanamipnconnectedinfill studiohanamipreview02 studiohanamipreview02antirepeat studiohanamipreview02antirepeat3m studiohanamipreview02artcoherentopensubstrate studiohanamipreview02artlocalwater studiohanamipreview02artopensubstrate studiohanamipreview02artoverhaul studiohanamipreview02bankcutbanks studiohanamipreview02brackend studiohanamipreview02calibratedforesteye studiohanamipreview02canopypassage studiohanamipreview02compositecalibrated studiohanamipreview02continuousdryvalley studiohanamipreview02crownaircurtain studiohanamipreview02crownairfresh studiohanamipreview02crownairlod studiohanamipreview02crownairraster studiohanamipreview02crownfallundercoat studiohanamipreview02detachedpetalsfuller studiohanamipreview02dielectricwater studiohanamipreview02dryvalleywitness studiohanamipreview02eyepair studiohanamipreview02floorassemblies studiohanamipreview02forestsoilmicrorelief studiohanamipreview02freshwaterscattering studiohanamipreview02grouped studiohanamipreview02humanlandforms studiohanamipreview02landscape studiohanamipreview02landscapegeotriage studiohanamipreview02leafcolortransfer studiohanamipreview02livingmeadowcontinuity studiohanamipreview02livingsurfaceroles studiohanamipreview02manifestsha1 studiohanamipreview02mappedwoodland studiohanamipreview02meadowrelief studiohanamipreview02naturaldrylandforms studiohanamipreview02naturalinletbanks studiohanamipreview02petaldepositundercoat studiohanamipreview02physicalmicroclasts studiohanamipreview02richmapcomposite studiohanamipreview02richvisual studiohanamipreview02rockmossfinish studiohanamipreview02sedimentcontour studiohanamipreview02sharedcanopyair studiohanamipreview02soilmantle studiohanamipreview02stockcanopycamera studiohanamipreview02terraingeomorphology studiohanamipreview02terrainraw studiohanamipreview02woodlandmap studiohanamishoredepositbands studiohanamiwildgrassfar studiohanamiwildgrasshigharea studiohanamiwildgrasslowsward studiohanamiwildgrasssettledprefix studiohanamiwildgrasstallopenstock studiohydraulicclosewitness studiohydraulicwitness studiolightingreadback studioseatwitness unattended userdir wayfinderreview waymarktest wildwoodstudiocoverage wildwoodstudiogroundtrial wildwoodstudioproject windowed'.split())
assert 'for(const FString& K:ExactBase)if(!Seen.Contains(K))return Reject' in a
assert 'for(const FString& K:Seen)if(!ExactBase.Contains(K)&&!SurfaceRiparianOptional.ContainsByPredicate' in a
opts=re.findall(r'TEXT\("([^"]+)"\)',a.split('const TArray<FString> SurfaceRiparianOptional={',1)[1].split('};',1)[0])
assert opts==['StudioHanamiPreview02CrownAirPlume','StudioHanamiPreview02VertexLivingMeadow','StudioHanamiPNBroadRosettes','StudioHanamiPNFineEcotone','StudioHanamiRiparianNomination']
assert 'SurfaceRiparianNamed&&Has(SurfaceRiparianOptional)' in a
assert 'SurfaceRiparianBits|=uint32(1)<<I' in a
assert 1<<opts.index('StudioHanamiRiparianNomination')==16
world=read('StudioWorld.cpp');forest=read('ForestArt.h')
arm=world.split('Run.Crowns.HanamiRiparianNomination=',1)[1].split(';',1)[0]
for required in ('HanamiPreview02ArtSurfaceRiparianScope()', 'StudioHanamiRiparianNomination','StudioHanamiPreview02ForestSoilMicrorelief','HanamiWoodlandExpansion'):
    assert required in arm,required
assert 'HanamiRiparianNomination=false' in forest
assert 'metrics->HanamiRiparianNomination&&metrics->Valid()' in forest

assert 'Lines[7]!=TEXT("ART_SURFACE_RIPARIAN_V1")||Lines[8]!=FString::FromInt(int32(SurfaceRiparianBits))||Requested!=GroundGuildCandidate' in a
assert 'bFixtureProfile&&(Lines[7]!=TEXT("-")||Lines[8]!=TEXT("-"))' in a
assert 'SameDLL,Reviewed' in a and 'HanamiPreview02::Owner' in a
assert 'HanamiPreview02Mask()!=HanamiPreview02::GroundGuildCandidate' in a.split('bool HanamiPreview02ArtSurfaceRiparianScope(){',1)[1]
for name in ('StudioHanamiPreview02Native.h','StudioHanamiArtWater.h','StudioHanamiArtOpenSubstrateScope.h','StudioWildGrassNative.cpp','StudioHanamiOuterCanopyNative.h','StudioRiverDryNative.cpp'):
    assert 'HanamiPreview02ArtSurfaceRiparianScope()' in read(name),name
assert 'HanamiPreview02ArtSurfaceRiparianScope()' in (R/'UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf8')
# exact static new alias path safely below current 160-character fixture path; nested old longest 99 chars.
leaf='D:/UnwrittenLands/Tests/WayfinderTest-Studio-Review-Preview02-1234-ArtSurfaceRiparian-r01'
assert len(leaf)==89 and len(leaf)+99<=259
print('Exact compact profile source scope PASS; native module, source assets and grouped evidence pending.')
