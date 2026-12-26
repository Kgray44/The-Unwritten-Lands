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
        for x in ("Run.NearTiles.Find(H)","Run.CanopyTiles.Find(H)","C->IsRegistered()","ActualRoots","ActualCherryRoots","HaloNative","HaloSeats","T->SeatedItems.Num())!=T->Instances","Item.InitialHeelWorld","Run.Biome.Name()","MediumShrubRouteClear","PhysicalConflict(P,E)","OverlapBlockingTestByChannel","Retained>=25","RadiusFromFocus(Pair.Key)>2","CP::Register","CloverPocketFrozenIds","reentry ids differ"):
            self.assertIn(x,p)
        self.assertIn("if(!WildwoodStudio::CloverPocket::Admit())",s)
        self.assertIn("STUDIO_CLOVER_POCKET_RESIDENT",s)
        self.assertIn("!(*T)->CloverPocketProcessed",s)
    def test_complete_canonical_roster_and_actual_habitat(self):
        s=read("ForestArtNative.cpp")
        self.assertIn("CompleteCloverSeats=SeatWitness&&WildwoodStudio::HanamiCloverPocketScope()",s)
        self.assertEqual(s.count("CompleteRiverRockSeats||CompleteCloverSeats"),2)
        self.assertIn("CompleteCloverSeats&&unsigned(Out.SeatedItems.Num())!=Out.Instances",s)
        n=read("StudioHanamiCloverPocketNative.h")
        for x in ("ActualCherryDistance<=12.","H.Biome.HanamiFloor>.45","H.Moisture>=.28&&H.Moisture<=.80","Light>=.25&&Light<=.82","A<25","A<9","Poses.Num()<16","STUDIO_CLOVER_POCKET_HABITAT","STUDIO_CLOVER_POCKET_SEARCH","heel_world_cm","actual_pose=1","actual_cherry_distance_m"):
            self.assertIn(x,n)
        self.assertNotIn("H.Biome.YoshinoShare>.18",n)
if __name__=="__main__": unittest.main()
