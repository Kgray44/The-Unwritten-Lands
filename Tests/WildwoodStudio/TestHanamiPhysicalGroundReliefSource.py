import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
S=ROOT/"Source/UnwrittenLands/WildwoodStudio"
class SourceTests(unittest.TestCase):
    def test_real_geometry(self):
        h=(S/"StudioHanamiPhysicalGroundRelief.h").read_text()
        self.assertIn("mesh.ApplyDryRockRelief",h)
        self.assertIn("MaxRiseM=.18, MaxAddedGrade=.18",h)
        self.assertIn("candidate.AddedGrade>MaxAddedGrade+.0002",h)
        self.assertIn("if(unsafe)for(unsigned a=0;a<3;++a)target[i[k+a]]=0.",h)
    def test_default_and_actual_mesh(self):
        a=(S/"StudioAdaptiveField.h").read_text()
        w=(S/"StudioWorld.cpp").read_text()
        self.assertIn("Stats* DryGround=nullptr",a)
        self.assertLess(a.index("PhysicalGroundRelief::Apply"),a.index("New.ClassifyHabitat"))
        self.assertIn("PhysicalGroundReliefTrial?&GroundReliefStats:nullptr",w)
        self.assertLess(w.index("ValidateAdaptiveCollision(Run,Plan,*Surface)"),w.index("STUDIO_HANAMI_PHYSICAL_GROUND_RELIEF"))
    def test_scope(self):
        h=(S/"StudioRoute.h").read_text()
        start=h.index('FString PhysicalGroundValue;')
        end=h.index('FString CloverValue;',start)
        q=h[start:end]
        for x in ("HanamiAttendedPreviewRequested()","ReviewedV2Requested()","StudioLocalPreviewV1","!FApp::IsUnattended()","!CanonicalDiagnostic","MappedDiagnostic","HabitatMosaic","HanamiCloverPocketRequested()","StudioHanamiMeadowEcotone","StudioHanamiOpenMeadowWalk","-PhysicalGroundRelief-"):
            self.assertIn(x,q)
if __name__=="__main__":unittest.main()
