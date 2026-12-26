from pathlib import Path
R=Path(__file__).resolve().parents[2]; B=R/'Source/UnwrittenLands/WildwoodStudio'
h=(B/'StudioHanamiPreview02Native.h').read_text();n=(B/'StudioHanamiPreview02Native.cpp').read_text();g=(B/'StudioWildGrassNative.cpp').read_text();w=(B/'StudioWorld.cpp').read_text()
for name in ('BankCutbanks','PhysicalMicroClasts','TerrainGeomorphology'):
 rows=[l for l in h.splitlines() if l.startswith('inline bool HanamiPreview02'+name+'(')]
 assert len(rows)==1 and 'FParse::Param' in rows[0] and 'HanamiPreview05Owner()||' not in rows[0],name
for name in ('CrownFallUndercoat','SoilMantle','FloorAssemblies'):
 assert h.count('inline bool HanamiPreview02'+name+'(')==1 and 'HanamiPreview02'+name+'(){return HanamiPreview05Owner()||' in h
assert 'Next->LowSward=FParse::Param' in g and 'Next->FarGrass=FParse::Param' in g and 'StudioVendorGrassDenseTrialReceipt.json' in g
assert 'Next->HighOpenArea=HanamiPreview05Owner()||' in g and 'Next->ConnectedInfill=HanamiPreview05Owner()||' in g
owner=n[n.index('bool ReadPreview05Owner(){'):n.index('HanamiPreview02::Mask ReadPreview02(){')]
assert 'owner_switch_scope' in owner and 'StudioHanamiPreview05Private' not in owner
launch=(R/'Tools/WildwoodStudio/PlayHanamiResearchPreview05.py').read_text()
for flag in ('LowSward','FarGrass','BankCutbanks','PhysicalMicroClasts','TerrainGeomorphology','CrownAirRaster','CrownAirLOD','ArtOpenSubstrate'):
 assert '-StudioHanamiPreview02'+flag not in launch and '-StudioHanamiWildGrass'+flag not in launch,flag
assert 'ChallengeRegisteredLowerWood(*this,Run,Focus,Now);' in w
print('PASS latest experimental flags remain separate; Owner05 source and grouped diagnostics preserved')
