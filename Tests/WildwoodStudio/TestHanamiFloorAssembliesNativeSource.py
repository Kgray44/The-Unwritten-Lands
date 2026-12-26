"""Static source contract only. Native registration and performance remain pending."""
from pathlib import Path
import unittest

SOURCE = Path(__file__).resolve().parents[2] / "Source/UnwrittenLands/WildwoodStudio"

class NativeAprons(unittest.TestCase):
    def get(self, name): return (SOURCE / name).read_text(encoding="utf-8")
    def test_exact_disposable_pair(self):
        s = self.get("StudioHanamiPreview02Native.cpp")
        self.assertIn('AssemblyRequested!=(AssemblyCandidateNamed||CompleteNamed)', s)
        self.assertIn('AssemblyControlNamed||AssemblyCandidateNamed', s)
        self.assertIn('!CompactArtProfile', s)
        self.assertIn('TEXT("StudioHanamiPreview02FloorAssemblies")', s)
        self.assertIn('HanamiPreview02ArtOverhaul()&&FParse::Param', self.get("StudioHanamiPreview02Native.h"))
    def test_actual_parent_and_real_support(self):
        s = self.get("StudioHanamiFloorAssembliesNative.h")
        for token in ("Matches!=1", "Exact->SourceHeel.ContainsNaN()", "ReadNearestSeat(*Holder,Surface",
                      "Actual.Id!=P.Id", "Actual.Source.IsEmpty()", "!Actual.Seated",
                      "!Actual.ProxyQueryCollision&&!Actual.MeshQueryCollision", "K<8",
                      "Surface.LineTraceComponent", "OverlapMultiByChannel", "C!=&Surface",
                      "HasBoth(K)", "Approved.Contains(Item.DriftParent)"):
            self.assertIn(token,s)
    def test_atomic_shared_contact_owner(self):
        s = self.get("StudioHanamiFloorAssembliesNative.h")
        for token in ("SeatsPerSlice=4", "ResidentCap=9", "SetVisibility(false)", "SetVisibility(true)",
                      "GroundContactLitter", "GroundContactCode", "Contact.ReleaseGroups",
                      "ECollisionEnabled::NoCollision", "SetCanEverAffectNavigation(false)",
                      "W.Actual!=W.Leaves+W.Wood", "C.Leaf>=4&&C.Wood>=1"):
            self.assertIn(token,s)
        owner = self.get("StudioGroundLifeNative.h")
        for token in ("Aprons.AddContactGroups(Key,Groups)", "Aprons.End(Contact)",
                      "Aprons.Retire(Key,Contact,true)", "NextApronTurn=!NextApronTurn",
                      "Count+A>DenseMax+PetalMax", "Aprons.Failed"):
            self.assertIn(token,owner)
        world=self.get("StudioWorld.cpp")
        self.assertIn("Aprons.Retire(It.Key(),Run.GroundLife.Contact,false)",world)
        self.assertIn("ClearDuff,Run.GroundLife.Aprons.Enabled",world)
    def test_no_baseline_roster_change(self):
        owner=self.get("StudioGroundLifeNative.h")
        self.assertIn("if(Coherent){auto Combined=Result.Items;",owner)
        self.assertIn("Result.ApronChildren.assign",owner)
        self.assertIn("const auto& Items=Result.Items",owner)
        self.assertIn("Aprons.Enabled=HanamiPreview02FloorAssemblies()",owner)

if __name__=="__main__":unittest.main()
