from pathlib import Path
s=(Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio/StudioHanamiPreview02Native.cpp').read_text()
assert 'TEXT("StudioHanamiPreview02MappedRichPhoto")' in s
assert 'const bool MappedRichPhoto=Seen.Contains' in s
block=s.split('if(MappedRichPhoto){FString MapArm,PhotoArm;',1)[1].split('if(HasWoodlandMap&&!MappedRichPhoto',1)[0]
for exact in ('!RichPhoto||!HasTriage||HasLandscapeGeo','!HasMappedWoodland||!HasWoodlandMap','Requested!=GroundGuildCandidate','!DryValleyWitness||!ContinuousDryValley','TerrainRaw||RichMapComposite||SharedSward||RichBrackenD','studiohanamipreview02antirepeat3m','-MapPhoto-','MapArm!=TEXT("candidate")','PhotoArm!=TEXT("reference")&&PhotoArm!=TEXT("calibrated")','mapped_rich_photo_fixture_only'):
    assert exact in block
assert 'if(HasMappedWoodland&&!MappedRichPhoto&&' in s
assert 'if(HasWoodlandMap&&!MappedRichPhoto&&' in s
assert 'STUDIO_HANAMI_MAPPED_RICH_PHOTOMETRIC' in s
assert 'solar_spectrum_calibrated_rich_only' in s
assert 'LandscapePhoto&&(!bFixtureProfile||HasLandscapeGeo' in s
assert 'Preview02OpticalTriage()?HanamiPreview02::GroupPhase::Forest' in s
profile=Path(r"D:\UnwrittenLands\Tests")/("WayfinderTest-Studio-Review-Preview02-Grouped-Landscape-RichVisual-RichPhoto-Photometric-OpticalTriage-GroundGuild-DryValley-ContinuousDryValley-MapPhoto-EyePair-r")
assert len(str(profile/"Saved/Screenshots/Preview02Forest/HanamiWalk04View7Auto.png"))<260
assert len(str(Path(str(profile)+"-Solar-")/"Saved/Screenshots/Preview02Forest/HanamiWalk04View7Auto.png"))<260
print('PASS exact named mapped rich photo scope; ordinary/raw/role separation and short forest/field phase preserved')
