"""Source-only gate intersection regression; not a native admission result."""
import re
from pathlib import Path
S=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp").read_text(encoding="utf8")
def named(n):return f'TEXT("{n}")'
base=S.split("const TArray<FString> ExactBase={",1)[1].split("};",1)[0]
optional=S.split("const TArray<FString> SurfaceRiparianOptional={",1)[1].split("};",1)[0]
B=set(re.findall(r'TEXT\("([^"]+)"\)',base));O={x.lower() for x in re.findall(r'TEXT\("([^"]+)"\)',optional)}
assert len(B)==84 and len(O)==5 and not B&O
# Complete rich recipe requires all exact base keys and optional bits 31.
R=B|O
W={"studiohanamipreview02coldstartwitness","wildwoodstudiocurtainreview"};P={"studiohanamipreview02coldplanning"}
def admitted_flags(alias,keys,mask,group,fixture=True):
 if not fixture:return False
 if alias=="plain":return keys==R and mask==2447 and group=="ground-guild"
 if alias not in ("reference","candidate"):return False
 expect=R|W|(P if alias=="candidate" else set())
 return keys==expect and mask==2447 and group=="ground-guild"
for arm in ("reference","candidate"):
 a=R|W|(P if arm=="candidate" else set())
 assert admitted_flags(arm,a,2447,"ground-guild")
 assert not admitted_flags("plain",a,2447,"ground-guild")
 assert not admitted_flags(arm,a,399,"transformation")
 assert not admitted_flags(arm,a,2447,"ground-guild",False)
 assert not admitted_flags(arm,a-{"studiohanamipreview02richvisual"},2447,"ground-guild")
 assert not admitted_flags(arm,a|{"studiohanamipreview02mappedwave"},2447,"ground-guild")
 assert not admitted_flags(arm,a^P,2447,"ground-guild")
 assert not admitted_flags(arm,a-W,2447,"ground-guild")
assert admitted_flags("plain",R,2447,"ground-guild")
# Link truth-table observations to each central source intersection.
assert "SurfaceRiparianBits!=31" in S
assert "Seen.Contains(TEXT(\"studiohanamipreview02coldplanning\"))!=SurfaceColdCandidate" in S
assert "if(HasLandscape&&(!bFixtureProfile||HasComposite||(HasCold&&!SurfaceCold)||HasCoat" in S
assert 'Seen.Contains(TEXT("studiohanamipreview02coherentgeology"))||HasComposite||(HasCold&&!SurfaceCold)||HasCoat' in S
assert 'SurfaceCold?(Requested!=GroundGuildCandidate||GroupMode!=TEXT("ground-guild")||!HasLandscapeGeo||!RichMapComposite||!SameDLL||!FApp::IsUnattended()):Requested!=Transformation' in S
assert "HasMappedWave&&(!HasLandscape||HasLandscapeGeo||HasTriage||HasComposite||HasCold" in S
assert "LandscapeSubstrate&&(!HasLandscape||LandscapePhoto||HasCold" in S
assert "HasCold&&(HasCoat||HasPhotometric||HasTriage)" in S
assert 'else if((DryValleyWitness||ContinuousDryValley)&&(!DryValleyWitness||!bFixtureProfile||Requested!=Transformation||GroupMode!=TEXT("transformation")||HasComposite||HasCold' in S
assert "if(SurfaceRiparianNamed&&!RetiredExperimental)" in S
assert 'Lines[7]!=TEXT("ART_SURFACE_RIPARIAN_V1")||Lines[8]!=FString::FromInt(int32(SurfaceRiparianBits))||Requested!=GroundGuildCandidate' in S
print("rich cold exact scope intersections source PASS; native still pending")
