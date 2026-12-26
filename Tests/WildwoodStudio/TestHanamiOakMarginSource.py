from pathlib import Path
root=Path(__file__).resolve().parents[2]
src=root/'Source/UnwrittenLands/WildwoodStudio'
if not src.exists():src=Path(__file__).parent
route=(src/'StudioRoute.h').read_text(encoding='utf-8')
native=(src/'StudioHanamiPreview02Native.cpp').read_text(encoding='utf-8')
art=(src/'ForestArt.h').read_text(encoding='utf-8')
source=(src/'ForestArtNative.cpp').read_text(encoding='utf-8')
assert 'TEXT("StudioHanamiPreview02OakMargin")' in native.split('const TArray<FString> FixtureOnly=',1)[1].split(';',1)[0]
assert 'if(OakMargin&&(!DisposableFailFast||!RichMapComposite||!SameDLL||!FApp::IsUnattended()||!bFixtureProfile||' in native
assert 'owner=0 release=0' in native.split('STUDIO_HANAMI_OAK_MARGIN',1)[1].split('\n',1)[0]
assert 'if(HanamiOakMarginRequested())' in route and '!HanamiPreview02Scope()||!HanamiPreview02RichMapComposite()' in route
assert 'StudioHanamiPreview02OakMargin="),OakMarginValue' in route
assert 'WayfinderTest-Studio-Coverage-OakCohort-' in route
assert 'if(mapped&&!OakMappedMargin(H.Biome))continue;' in art
assert 'B.WoodlandMapStrength>=.55||(B.WoodlandMapStrength>0.&&B.Closure>=.53&&B.Density>=.34)' in art
assert 'B.SignatureDistrictInterior<=.42&&B.SignatureGroveIntent<=.35&&B.SignatureCore<=.18' in art
assert 'const int OakSteps=mapped?5:3;const double OakStep=mapped?1.5:3.' in art
assert 'if(Near<4.4)' in art and 'if(Near>11.)' in art
assert 'STUDIO_HANAMI_OAK_MARGIN_TILE' in (src/'StudioWorld.cpp').read_text(encoding='utf8')
assert '8+(OakCohortCommandScope()?1:0)+(HanamiYoshinoCommandScope()?1:0)+(HanamiIndyAdultRequested()?1:0)' in source
assert 'StudioOakRuntimeMaterialReceipt.json' in source and 'StudioOakCohortReceipt.json' in source
assert 'UE_ARRAY_COUNT(OakCohortPrivate::ContentFiles)!=46' in source and 'UE_ARRAY_COUNT(OakRuntimeMaterialPrivate::GraphFiles)!=24' in source
assert 'Actual registered Oak runtime surface missing' in source and 'if((Oak||Cherry)' in source
print('PASS source-only exact gated mapped Oak addition, original legacy route, protected cherry core, exact separate wind roster and prior asset/collider seals retained; no native')
