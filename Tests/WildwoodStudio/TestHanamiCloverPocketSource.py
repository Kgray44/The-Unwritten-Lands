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
    def test_no_replan_in_live_halo_and_bounded_diagnostic_logs(self):
        s=read("StudioWorld.cpp")
        p=s[s.index("if(WildwoodStudio::HanamiCloverPocketScope()&&Surface)"):s.index("if(Run.Crowns.ShadeCoverage&&Surface)")]
        self.assertNotIn("MakeStudioArtPlan",p)
        self.assertIn("Tile->CloverCanonicalPlan=Plan.Items",s)
        self.assertIn("CloverCanonicalPlanCaptured",p)
        self.assertIn("CloverLastResidentFocus.GetValue()!=K",s)
        n=read("StudioHanamiCloverPocketNative.h")
        self.assertIn('TEXT("StudioHanamiCloverHabitatDetail")',n)
        self.assertIn("if(Detail){UE_LOG",n)
        self.assertIn("STUDIO_CLOVER_POCKET_HABITAT_SUMMARY",n)
    def test_endpoint_reacquisition_preserves_exact_capture_gate(self):
        s=(ROOT.parent/"UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
        stage=s[s.index("if(Stage==8){ // real short W correction"):s.index("if(Stage==7){ // restore actual player view")]
        for x in ("GameKey(EKeys::W,true)","DryCorridor(Walker->GetActorLocation(),Dir,Pulse","CorrectionPulses>=6","Delta.Size()>.75","Delta.Size()>1.8","FVector2D::Distance(M,Nominal)>.75","canonical eye before real station arrival"):
            self.assertIn(x,s)
        for x in ("Release();MoveLease(true)","SetStage(2)","pawn_relocated=0"):
            self.assertIn(x,stage)
        self.assertNotIn("Teleport",stage)
    def test_real_positive_site_scope_and_short_walk(self):
        route=read("StudioRoute.h")
        scope=route[route.index("inline bool HanamiCloverSiteSurveyScope"):route.index("inline bool ProjectEnabled")]
        for x in ("HanamiCloverPocketScope()","StudioHanamiCanonicalEye","StudioHanamiWalk","StudioSeatWitness","-SpringFloor-CloverPocket-SiteSurvey-","RenderOffscreen"):
            self.assertIn(x,scope)
        # The shared Hanami owner admission requires this token; the
        # specific survey dispatcher precedes the ordinary lake walk.
        self.assertIn(' FParse::Param(Args,TEXT("StudioHanamiWalk"))&&!FParse::Param(Args,TEXT("StudioHanamiCanonicalEye"))',scope)
        self.assertNotIn('!FParse::Param(Args,TEXT("StudioHanamiWalk"))',scope)
        world=read("StudioWorld.cpp")
        probe=world[world.index("bool AIsland::StudioCloverSurveySeed"):world.index("bool AIsland::StudioMixedWalkPlans")]
        for x in ("0x48414e414d493031","CloverPocketCount<16","CloverPocketIds!=Target.Digest","GetInstanceTransform","Supports(*Surface,Pose,Gap,Bury)","H.Moisture>=.28&&H.Moisture<=.80"):
            self.assertIn(x,probe)
        ui=(ROOT.parent/"UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
        study=ui[ui.index("static FORCENOINLINE bool StudioCloverPositiveSiteStep"):ui.index("// Geography diagnostics use explicit")]
        for x in ("{-82,198},{158,58},{-162,202}","StudioCoverageResident(M,Near,Far)","DryCorridor","Motion->Begin(*Walker)","GameKey(EKeys::W,true)","Motion->ReadCurrent","PC->FirstPersonWalk()","ProjectWorldLocationToScreen(Heel,Pixel)","postcommit_relocations=0","optical_pending=1"):
            self.assertIn(x,study)
        self.assertEqual(study.count("TeleportTo("),1)
        self.assertLess(study.index("TeleportTo("),study.index("Motion->Begin(*Walker)"))
    def test_known_site_camera_capture_wait_is_not_identity_failure(self):
        route=read("StudioRoute.h")
        scope=route[route.index("inline bool HanamiCloverKnownSiteScope"):route.index("inline bool ProjectEnabled")]
        self.assertIn("HanamiCloverSiteSurveyScope()",scope)
        self.assertIn("-KnownSite-",scope)
        ui=(ROOT.parent/"UI/WayfinderStudioCoverageReview.cpp").read_text(encoding="utf8")
        study=ui[ui.index("static FORCENOINLINE bool StudioCloverPositiveSiteStep"):ui.index("// Geography diagnostics use explicit")]
        for x in ("Rank=4;SeatTry=1","if(Known)return Abort(Reason)","Target.Tile!=FIntPoint(12,3)","Target.Index!=7","0xcb83c0f1cc866f88ull","CameraStable<3","CapturePixel=Pixel","STUDIO_CLOVER_SITE_CAPTURE_COMMIT","if(!Settled())return true;"):
            self.assertIn(x,study)
        hold=study[study.index("    if(Stage==5){"):]
        self.assertNotIn("if(!Settled()||",hold)
        self.assertIn("PawnDrift>.08||EyeDrift>.1||FovDrift>.03||AimDrift>.1",hold)
        self.assertIn("!Projection||PixelDrift>.5",hold)
        self.assertLess(hold.index("if(!Settled())return true;"),hold.index("STUDIO_CLOVER_SITE_CAPTURE_COMMIT"))
if __name__=="__main__": unittest.main()
