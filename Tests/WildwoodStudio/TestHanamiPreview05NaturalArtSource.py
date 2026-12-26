from pathlib import Path
R=Path(__file__).resolve().parents[2];B=R/'Source/UnwrittenLands/WildwoodStudio'
def run():
 h=(B/'StudioHanamiPreview02Native.h').read_text();n=(B/'StudioHanamiPreview02Native.cpp').read_text()
 for name in ('NaturalDryLandforms','PetalDepositUndercoat','CanopyPassage','CrownFallUndercoat'):
  assert 'HanamiPreview02'+name+'(){return HanamiPreview05Owner()||' in h
 assert '9487083bcc7f9cdf8aa3e06ef9abb3fa0d6ca6e890482abe04fe77029e139277' in n
 for k in ('pn_infill=1','open_area=1','crown_fall=1','leaf_color=1','canopy_passage=1','fresh_scattering=1','dielectric=1','natural_landforms=1'):
  assert k in n
 w=(B/'StudioHanamiArtWater.h').read_text();assert 'const bool Owner=HanamiPreview05Owner();' in w and 'StudioHanamiWaterDielectricAuthorFresh.json' in w and 'StudioHanamiWaterDielectricAdditiveTransfer.json' in w
 leaf=(B/'StudioHanamiLeafColorScope.h').read_text();assert 'HanamiPreview05Owner()||(HanamiPreview02ArtOverhaul()' in leaf and '(!HanamiPreview05Owner()&&!HanamiPreview02GroupedScope())' in leaf
 g=(B/'StudioWildGrassNative.cpp').read_text();assert 'Next->HighOpenArea=HanamiPreview05Owner()||' in g and 'Next->ConnectedInfill=HanamiPreview05Owner()||' in g and 'StudioPNConnectedBladeTrialReceipt.json' in g
 world=(B/'StudioWorld.cpp').read_text();assert 'Owner04Physical' not in world and 'Spec.NaturalDryLandforms' in world and 'HanamiPreview05ExpectedGeometry()' in world
 launch=(R/'Tools/WildwoodStudio/PlayHanamiResearchPreview05.py').read_text()
 assert 'o["content_count"]==1708' in launch and 'RECIPE_FEATURES<=set(d["actual_required_features"])' in launch and 'StudioHanamiPetalDepositReceipt.json' in launch and 'StudioHanamiLeafColorTransferReceipt.json' in launch and 'StudioPNConnectedBladeTrialReceipt.json' in launch
 assert 'actual_compass_routes' in launch and 'actual_variometer_audio' in launch and 'actual_crown_fall_positive' in launch
 assert 'Hanami-PrivatePreview05-Owner' in launch and 'no_save' in launch and 'HanamiPrivatePreview05Runtime' in launch
 assert '-StudioHanamiPreview02CrownFallUndercoat' not in launch and '-StudioHanamiWildGrassHighArea' not in launch
 print('PASS natural art Owner05 closed source recipe and exact delivery profile')
if __name__=='__main__':run()
