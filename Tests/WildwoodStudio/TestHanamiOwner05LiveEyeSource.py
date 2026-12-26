"""Source-only proof that Owner05 smoke reads actual main view without a fixture eye override."""
from pathlib import Path
R=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
s=(R/'WildwoodStudio/StudioLightingStudy.cpp').read_text(encoding='utf8')
r=(R/'Radiance/Raster.cpp').read_text(encoding='utf8')
assert 'Owner05LiveEyeActive.Store(Owner04Live&&HanamiPreview05Smoke())' in s
assert 'Owner05LiveEyeActive.Store(false)' in s
assert 'return Owner05LiveEyeActive.Load()' in s
p=r.split('if(WildwoodStudio::HanamiOwner05LiveEyeEvidenceActive()',1)[1].split('}else CacheWasActive=false',1)[0]
for value in ('View->FinalPostProcessSettings','Family.ExposureSettings.bFixed','View->GetLastEyeAdaptationExposure()','View->GetLastAverageSceneLuminance()','GetValueOnRenderThread()','Flags.LumenGlobalIllumination','gpu_ray_dispatch_proven=0 fixture=0 release=0'):
    assert value in p,value
for forbidden in ('SetBy','SetAutoExposure','SetExposure','SetPreview02EyePairAuto','HanamiCalibratedForestEyeSource'):
    assert forbidden not in p
print("Owner05 actual live main-view evidence source PASS; no native or renderer/visual acceptance.")
