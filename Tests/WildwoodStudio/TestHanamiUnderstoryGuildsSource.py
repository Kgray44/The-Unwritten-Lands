import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
def read(n): return (R/n).read_text(encoding='utf8')
class Guilds(unittest.TestCase):
 def test_opt_in_only(self):
  A,H,W,Q=map(read,('ForestArt.h','HanamiSpringHabitatV8.h','StudioWorld.cpp','StudioRoute.h'))
  self.assertIn('bool HanamiUnderstoryGuilds=false',A);self.assertIn('const bool Guilds=V8&&metrics.HanamiUnderstoryGuilds',A)
  self.assertIn('if(V8&&!Guilds&&!HanamiSpringHabitat::Shade(h,light))continue;',A)
  self.assertIn('if(Guilds&&!HanamiSpringHabitat::ShadeGuild(h,light,ri))continue;',A)
  self.assertLess(A.index('roll>=weight[ri]'),A.index('ShadeGuild(h,light,ri)'))
  self.assertIn('case 0:return Shade(H,Light)',H);self.assertIn('RoleIndex==1?1.40:.85',H)
  self.assertIn('Run.Crowns.HanamiUnderstoryGuilds=WildwoodStudio::HanamiUnderstoryGuildsScope()',W)
  scope=Q[Q.index('inline bool HanamiUnderstoryGuildsScope'):Q.index('inline bool ProjectEnabled')]
  for s in ('!HanamiAttendedPreviewRequested()','FApp::IsUnattended()','HanamiSpringHabitatV8Scope()','-UnderstoryGuilds-','StudioHanamiUnderstoryGuildTrial='):self.assertIn(s,scope)
  self.assertIn('!HanamiUnderstoryGuildsScope()))return false;',Q)
 def test_unchanged_scale_caps_and_measured_route(self):
  A,H,W=map(read,('ForestArt.h','HanamiSpringHabitatV8.h','StudioWorld.cpp'))
  for s in ('HanamiSpringHabitat::ShadeScale(Unit(k^11ull))','constexpr unsigned limits[]={24,4,6,6}','plan.Items.size()>=TileBudget','colony>=3','std::abs(p.HeightM-expected)>.025','HanamiSpringHabitat::Eligible(p)'):self.assertIn(s,A)
  self.assertIn('Size->WidthM,Size->DepthM,Size->HeightM,P.Scale,P.NX,P.NY,P.NZ',W)
  self.assertIn('P.TargetLengthM!=0.',W);self.assertIn('Run.HanamiWalk.Found',W)
  self.assertIn('TileBudget',A);self.assertIn('Height*Horizontal/Length',H);self.assertIn('>.90+Radius',H);self.assertIn('Segment(Spawn,ArrivalEnd)&&Segment(Approach,Grove)&&Segment(Grove,Bank)',H)
if __name__=='__main__': unittest.main()
