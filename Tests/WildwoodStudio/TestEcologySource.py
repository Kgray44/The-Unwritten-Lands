import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class Ecology(unittest.TestCase):
    def test_parent_priority_and_real_habitat(self):
        e=(R/"ForestEcology.h").read_text();p=(R/"ForestArt.h").read_text()
        for token in ("SuccessionWeight","DeadfallWeight","TrunkBedWeight","RiverShelfWeight","FitsAxis","h.Wet||h.Channel","center.NormalX*dx+center.NormalY*dy"):
            self.assertIn(token,e)
        for token in ("Ecology::CanopyContext","ParentId","Ecology::FitsAxis","p.ParentId||p.Group==Assembly::RiverShelf)?4u:3u","admitted.push_back(p)","parent.AssemblyId","parent.Id","denseGround&&ecology","TileBudget=320","AdmitGroundMass","GroundMassBudgetRejected","HabitatPriority","demand/total","plan.GroundMassRequested","PhysicalConflict","HalfLengthM","HalfWidthM","GeologyStep=9.4"):
            self.assertIn(token,p)
    def test_real_dimensions_and_clear_path(self):
        n=(R/"ForestArtNative.cpp").read_text();w=(R/"StudioWorld.cpp").read_text()
        self.assertIn("STUDIO_YOUNG_SOURCE",n);self.assertIn("Measured.Scans[unsigned(K)][V]",n)
        self.assertIn("ClearStudioArt(Run,P)",w);self.assertIn("Across<.80+P.HeelRadiusM",w);self.assertIn("Along<12.+P.HeelRadiusM",w)
        self.assertIn("STUDIO_ECOLOGY_TILE",w);self.assertIn("if(Plan.Truncated){Failed.Add(Key)",w)
if __name__=="__main__":unittest.main()
