from pathlib import Path
import unittest
class ShoreFit(unittest.TestCase):
 def test_exact_source_and_physical_limits(self):
  r=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
  a=(r/'StudioRiverOpenGravel.h').read_text(); b=(r/'StudioRiverDryPopulation.h').read_text(); n=(r/'StudioRiverDryNative.cpp').read_text()
  for x in ('Options.Scale<.75','Options.StrictDryDrainage&&q.DrainageM<=.35','points.size()/24','std::hypot(GX,GY)>.25','lo=std::max(lo,v.L-.03)','v.H+.01','out.VisibleInterior*2<out.Interior','Options.Scale*(ax.X*c.X+ay.X*c.Y+n.X*z)'):
   self.assertIn(x,a)
  for x in ('ShoreFitAttemptCap=48','ShoreCandidateCheckCap=96','Tier==0?1.:Tier==1?.85:.75','Sheet.Reject==ThinSheetReject::SupportInterval','shoreArt&&Q.DrainageM<=.35','Crest>.10','Scale,FittedPlane'):
   self.assertIn(x,b)
  for x in ('FVector(P.Scale))*Frame','ActualPose.GetScale3D().Equals(FVector(P.Scale)','native_plant_root_trace','actual_drainage','actual_terrain_trace','actual_rim_gap','STUDIO_HANAMI_SHORE_FIT_SCALE','STUDIO_HANAMI_SHORE_ADAPTIVE_FIT_TILE','Endpoints!=Points.size()*2'):
   self.assertIn(x,n)
if __name__=='__main__':unittest.main()
