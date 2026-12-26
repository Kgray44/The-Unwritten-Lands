from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[1]/"Source/UnwrittenLands/WildwoodStudio"
C=(R/"PNMeadowConnectedBladeSeat.h").read_text()
class ConnectedBladeSource(unittest.TestCase):
 def test_true_source_rigid_seat(self):
  for t in ('std::array<G::Root,2> Bottom{},Emergence{}','Difference(W::Offset(B,S.Bottom[I]),HC)','Difference(W::Offset(B,S.Emergence[I]),HC)','X-HC.X,Y-HC.Y,(Low+High)*.5-HC.Z','ExistingRoots.Clears(Roots)','RootClear(RX,RY,.004)','W::MaxBurial','W::MinEmergence'):
   self.assertIn(t,C)
 def test_shared_real_budget_and_stock(self):
  for t in ('Limit.Roots-Used.Roots<2','Used.Roots+=2','Used.Source+=Tris;Used.Fallback+=Tris','W::Density(Q,Sun(RX,RY,Q),Slow)','ExistingRoots.Add(Roots)'):
   self.assertIn(t,C)
  self.assertNotIn('LoadObject',C)
if __name__=="__main__":unittest.main()
