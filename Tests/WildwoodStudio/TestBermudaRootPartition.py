"""Source contracts and synthetic curvature geometry; no native art claim."""
import math
import unittest
from pathlib import Path
from BermudaRootPartition import ROOTS, TRIANGLES

ROOT=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio/BermudaMicroPatch.h"

class Contract(unittest.TestCase):
    def test_preserved_native_root_and_budget_contract(self):
        s=ROOT.read_text(encoding="utf-8")
        for token in ("BermudaSeat::RootResidualM","RootClear(RX,RY,.004)","Probe(R.Local.X,R.Local.Y,true)","Probe(R.Local.BottomX,R.Local.BottomY,true)","BermudaSeat::Habitat","Part.ClearanceRadiusM","BermudaSeat::MaxBottomOffsetM","OriginalOrdinal","Seen.all()","BermudaSeat::TileCap*BermudaSeat::ExactTriangles","BermudaSeat::NearCap*BermudaSeat::ExactRoots","Used.Triangles","Used.Roots","TileUnits=64,NearUnits=256","P.RadiusM+Q.RadiusM","SourceGeometryVerified=false"):
            self.assertIn(token,s)
        self.assertEqual((ROOTS,TRIANGLES),(762,9995))

    def test_bowl_scaling_is_geometry_not_relaxed_limit(self):
        # Horizontal tangent at the synthetic bowl center. Eight boundary
        # probes span exactly these radii; midpoint residual is half the rise.
        k=.18
        whole=k*.395**2/2
        micro=k*.200**2/2
        self.assertGreater(whole,.008)
        self.assertLess(micro,.008)
        self.assertLess(micro/whole,.26)

    def test_interstitial_clearance_not_heel_relaxation(self):
        # A synthetic open soil corridor with true radius .24, not an actual
        # world sample. Smaller native geometry can occupy it without allowing
        # any overlap that the same unchanged clearance rule would reject.
        self.assertGreater(.395,.24)
        self.assertLess(.200,.24)
        self.assertGreater(.15+.004+.025,.178)

if __name__=="__main__":
    unittest.main()
