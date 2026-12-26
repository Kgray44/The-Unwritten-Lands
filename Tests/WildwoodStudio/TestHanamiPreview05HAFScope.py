from pathlib import Path
R=Path(__file__).resolve().parents[2]; B=R/'Source/UnwrittenLands/WildwoodStudio'
n=(B/'StudioHanamiPreview02Native.cpp').read_text(); h=(B/'StudioHanamiPreview02Native.h').read_text(); w=(B/'StudioHanamiArtWater.h').read_text(); l=(R/'Tools/WildwoodStudio/PlayHanamiResearchPreview05.py').read_text()
owner=n[n.index('bool ReadPreview05Owner(){'):n.index('HanamiPreview02::Mask ReadPreview02(){')]
for flag in ('StudioHanamiPreview02HumanLandforms','StudioHanamiPreview02CrownAirFresh','StudioHanamiPreview02LivingSurfaceRoles','StudioHanamiPreview02ArtLocalWater','StudioHanamiOuterCanopyStock','StudioHanamiPreview02LivingMeadowContinuity'):
 assert flag in n and flag not in owner and flag not in l, flag
assert 'HanamiPreview05Owner()' not in next(x for x in h.splitlines() if x.startswith('inline bool HanamiPreview02HumanLandforms('))
assert 'inline bool LocalWaterRequested(){return FParse::Param' in w
assert 'GridValid!=0.f&&(Initial||!LocalWaterRequested())' in w
assert '-Outer-HAF-r01' in w and '-Outer-HAF-r01' in n
assert 'if(!Owner&&' in w and 'ExactFile(Dir/TEXT("StudioHanamiWaterDielectricAuthorFresh.json")' in w
assert '9487083bcc7f9cdf8aa3e06ef9abb3fa0d6ca6e890482abe04fe77029e139277' in owner and '9487083bcc7f9cdf8aa3e06ef9abb3fa0d6ca6e890482abe04fe77029e139277' in l and 'o["content_count"]==1708' in l
print('PASS HAF native diagnostics retained; closed Owner05 does not admit new flags, current exact content count/map only')
