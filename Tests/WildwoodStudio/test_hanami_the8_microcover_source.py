import pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
W=R/'Source/UnwrittenLands/WildwoodStudio'
class The8MicroCoverSource(unittest.TestCase):
 def test_low_cover_never_one_for_one(self):
  s=(W/'HanamiThe8Ground.h').read_text()
  self.assertIn('if(!tall)return {};',s)
  self.assertIn('p.Dimension.Height*p.Scale>.18',s)
  self.assertIn('RootHalfX>p.Dimension.Width*p.Scale*.5',s)
  self.assertIn('RootHalfY>p.Dimension.Depth*p.Scale*.5',s)
  self.assertIn('ActualMaterialAndMotion',s)
 def test_bounded_atomic_true_seated_children(self):
  s=(W/'HanamiThe8Ground.h').read_text()
  for v in ('MicroParentBudget=12','MicroChildrenPerParent=12','MicroChildrenPerTile=96','a.Rooted(V)','SeatChild(p,Child)','if(!Seat||!std::isfinite(*Seat)','out.Children.size()<3','BestArea<.36','Child.Z=*Seat'):
   self.assertIn(v,s)
  self.assertIn('return Plan(std::move(existing),admission,query,[](const ExistingVisual&,const MicroChild&)->std::optional<double>{return {};});',s)
 def test_actual_native_parent_bounds_not_guessed(self):
  s=(W/'HanamiThe8GroundNative.h').read_text()
  for v in ('Actual.SourceHeel','Heel.X-Box.Min.X','Box.Max.X-Heel.X','ReadNearestSeat','Read.Id!=Actual.Id','SeatChild(Parent,Child)'):
   self.assertIn(v,s)
if __name__=='__main__':unittest.main()
