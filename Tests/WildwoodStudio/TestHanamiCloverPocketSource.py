import pathlib, unittest
ROOT=pathlib.Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
def read(n): return (ROOT/n).read_text(encoding="utf8")
class CloverPocketSource(unittest.TestCase):
    def test_scope(self):
        s=read("StudioRoute.h")
        for x in ("HanamiAttendedPreviewRequested()","HanamiMappedV7Requested()","-SpringFloor-CloverPocket-","StudioHanamiPetalGroundTrial","StudioHanamiMeadowV9","StudioHanamiAsyncStreamPacing","StudioYoungGrowthTrial"):
            self.assertIn(x,s[s.index("inline bool HanamiCloverPocketScope"):s.index("inline bool ProjectEnabled")])
        self.assertIn("HanamiCloverPocketRequested()&&!HanamiCloverPocketScope()",s)
        self.assertIn('TEXT("StudioHanamiDecorativeCloverPocketTrial"),TEXT("StudioYoungGrowthTrial")',s)
    def test_fail_closed(self):
        s=read("StudioHanamiCloverPocketNative.h")
        for x in ('__has_include("StudioHanamiCloverPocketPrivate.h")','CloverPocketPrivate::ApprovedStaticResearch','ContractSHA256','StudioHanamiCloverPocketReceipt.json','ContentSHA1','Source(3)','IsNaniteEnabled()','BLEND_Opaque','IsTwoSided()','SupportCount!=6','S->Scale!=1.'):
            self.assertIn(x,s)
        self.assertEqual(s.count("Content/CherryBlossom/"),10)
        self.assertNotIn("Fallen_Petals",s)
        self.assertNotIn("Source(7)",s)
    def test_static_seat_identity(self):
        s=read("StudioHanamiCloverPocketNative.h")
        for x in ("Cap=32","RadiusM=.055","H.WaterDepthM<=.001","H.Slope<=.24","H.NormalZ>=.95","Gap<=.35&&Bury<=.55","Hit.ImpactNormal*.03","MakeFromZX","Supports(Surface,Actual,G,B)","GetInstanceTransform(Index,Actual,true)","FVector::OneVector","SetCollisionEnabled(ECollisionEnabled::NoCollision)","SetCanEverAffectNavigation(false)","SetEvaluateWorldPositionOffset(false)","Tile.Components.Add(Batch)","Poses.Num()<16"):
            self.assertIn(x,s)
        self.assertNotIn("Tile.SeatedItems.Add",s)
        self.assertNotIn("Tile.Instances+=",s)
        self.assertNotIn("Tile.IdDigest=",s)
    def test_native_halo_clearance_and_residency(self):
        s=read("StudioWorld.cpp")
        p=s[s.index("if(WildwoodStudio::HanamiCloverPocketScope()&&Surface)"):s.index("if(Run.Crowns.ShadeCoverage&&Surface)")]
        for x in ("Run.NearTiles.Find(H)","Run.CanopyTiles.Find(H)","C->IsRegistered()","ActualRoots","Item.InitialHeelWorld","Run.Biome.Name()","MediumShrubRouteClear","PhysicalConflict(P,E)","OverlapBlockingTestByChannel","Retained>=25","RadiusFromFocus(Pair.Key)>2","CP::Register","CloverPocketFrozenIds","reentry ids differ"):
            self.assertIn(x,p)
        self.assertIn("if(!WildwoodStudio::CloverPocket::Admit())",s)
        self.assertIn("STUDIO_CLOVER_POCKET_RESIDENT",s)
        self.assertIn("!(*T)->CloverPocketProcessed",s)
if __name__=="__main__": unittest.main()
