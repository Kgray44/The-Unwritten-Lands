import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class GroundMass(unittest.TestCase):
    def test_exact_real_scan_dimensions_and_separate_measurement(self):
        n=(R/"ForestArtNative.cpp").read_text()
        for witness in ('EnsureScanReady(Mesh,K,V,Error)','Mesh->GetBoundingBox()','Measured.Scans[R][V]=Size','STUDIO_GROUND_SOURCE','SourcePackage(K,V)'):
            self.assertIn(witness,n)
        p=(R/"ForestArt.h").read_text()
        for witness in ('metrics->Scan(role,variant)','std::clamp(target/maxDim,.76,1.65)','MeasureGroundCoverage','m.RX','h.Wet||h.WaterDepthM>.001','if(!Accept(p))continue','p.Group==Assembly::GroundMass?5u','TileBudget=320'):
            self.assertIn(witness,p)
    def test_far_canonical_and_witness_only(self):
        p=(R/"StudioWorld.cpp").read_text();a=(R/"StudioArrivalPlan.h").read_text()
        self.assertIn('Sample,Clear,&Run.Crowns,!Canopy,true,Canopy,Run.Biome.Active())',p)
        self.assertIn('sample,Clear,&crowns,false,true,false,mapped)',a)
        self.assertIn('FApp::IsUnattended()&&FParse::Param(FCommandLine::Get(),TEXT("StudioGroundFootprintWitness"))',p)
        self.assertIn('owned_only=1',p)
if __name__=="__main__":unittest.main()
