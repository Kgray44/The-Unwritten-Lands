import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class MappedWaveAvatarMaskSource(unittest.TestCase):
 def test_exact_scoped_avatar_restore_and_early_mask(self):
  src=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text(encoding='utf-8-sig')
  start=src.index('if(WildwoodStudio::MappedWaveNative::Requested())')
  end=src.index('STUDIO_MAPPED_WAVE_ENABLE',start)
  q=src[start:end]
  self.assertIn('WaveAvatar=Walker;WaveAvatarWasHidden=Walker->IsHidden();WaveAvatarLease=true;Walker->SetActorHiddenInGame(true)',q)
  self.assertIn('A->SetActorHiddenInGame(WaveAvatarWasHidden)',q)
  self.assertIn('WaveAvatar.Get()!=Walker||!Walker->IsHidden()',q)
  self.assertIn('WaveClean();return Fail(Why)',q)
  self.assertIn('FCollisionQueryParams PatchParams(SCENE_QUERY_STAT(MappedWavePatchSight),true,Walker)',q)
  self.assertLess(q.index('ValidateStartMask(WaveMaskPending,WaveWetPolygons)'),q.index('WMapped::State.Enabled=true'))
  self.assertEqual(q.count('SetActorHiddenInGame('),2)
 def test_actual_png_class_gate(self):
  s=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioMappedWaveMaskPreflight.h').read_text(encoding='utf-8-sig')
  for x in ('FImageUtils::DecompressImage','Image.SizeX!=1280||Image.SizeY!=720','C.R==186&&C.G==186&&C.B==255','Water(X-1,Y)&&Water(X+1,Y)&&Water(X,Y-1)&&Water(X,Y+1)','Interior>=24&&Fraction>=.70','return All;'):self.assertIn(x,s)
if __name__=='__main__':unittest.main()
