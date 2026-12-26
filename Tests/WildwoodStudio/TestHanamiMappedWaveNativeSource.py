import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands"
W=R/"WildwoodStudio"
def read(p):return (W/p).read_text()
class T(unittest.TestCase):
 def test_private_separate_route(self):
  s=read("StudioHanamiPreview02Native.cpp")
  for x in ("mapped_wave_fixture_scope","mapped_wave_buffer","HasMappedWave&&(!HasLandscape||HasLandscapeGeo||HasTriage||HasComposite||HasCold||HasPhotometric||HasCoat",'!FPaths::GetCleanFilename(Dir).Contains(TEXT("-MappedWave-")',"HanamiPreview02MappedWaveArm()!=0)return false;","mapped_water_only=1","owner=0 release=0"):
   self.assertIn(x,s)
  self.assertIn("ContinuousDryValley&&!LandscapeAsync",s)
 def test_actual_domain_clock_owner(self):
  s=read("StudioMappedWaveNative.h");v=read("StudioWaveActionPreviewNative.h");g=read("StudioControlledGustFrontNative.h")
  self.assertIn("State.Ready=true",s);self.assertIn("Transform.GetRotation().Equals",s)
  self.assertIn("MappedWaveNative::State.Origin.X*.01:12.",v)
  self.assertIn("MappedWaveNative::State.FirstAtlas=Air.Seconds",v)
  self.assertIn("!MappedWaveNative::State.Enabled",v)
  self.assertIn("MappedWaveNative::Spinup(Clock):Clock",g)
  self.assertIn("(Position.X-Origin.X)*.01",g)
  self.assertIn("Study.Observe(*Snap)",v);self.assertIn("GPU.Push(Domain,*Atlas)",v)
  self.assertIn("MappedWaveNative::State.Center.X*.01",read("StudioSurfaceWindNative.h"))
 def test_actual_collision_visibility_raster_and_owner(self):
  u=(R/"UI/WayfinderStudioCoverageReview.cpp").read_text()
  for x in ("StudioCoverageSeat(LocalSeat,Walker,Seat)","StudioHydraulicWaterWitness(Proof","Wet.MeanDepth<25.","MappedWavePatchSight","ProjectWorldLocationToScreen(Corners[K]","STUDIO_MAPPED_WAVE_WET_POLYGON","CanonicalTransport::Read(GFrameCounter,WaveEye","WaveBaseline>=8&&Spin>=60.","WaterGustSeriesBegin","WaterGustSeriesEnd","STUDIO_MAPPED_WAVE_PASS","actual_visual_acceptance=0 new_long_claim=0 new_geo_claim=0"):
   self.assertIn(x,u)
  self.assertLess(u.index("STUDIO_MAPPED_WAVE_WET_POLYGON"),u.index("WMapped::State.Enabled=true"))
if __name__=="__main__":unittest.main()
