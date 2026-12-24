from pathlib import Path
import unittest
P=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class ResidencySource(unittest.TestCase):
 def test_registered_readback(self):
  s=(P/'ForestArtNative.cpp').read_text(encoding='utf8')
  part=s.split('void LogNativeResidency',1)[1].split('void SetStudioWind',1)[0]
  for t in ('IsRegistered()','StudioNativeTree','GetSkinnedAsset()','HasValidNaniteData()','NaniteResourcesPtr.Get()','ENQUEUE_RENDER_COMMAND','IsAsyncUpdateInProgress()','NumResidentClusters','NumClusters','VoxelMaterialsMask','GetQualityScaleFactor()','GetMaxStreamingPages()'):
   self.assertIn(t,part)
  for t in ('LoadObject','PrefetchResource','FlushRenderingCommands','SetWithCurrentPriority','RequestNanitePages'):
   self.assertNotIn(t,part)
if __name__=='__main__':unittest.main()
