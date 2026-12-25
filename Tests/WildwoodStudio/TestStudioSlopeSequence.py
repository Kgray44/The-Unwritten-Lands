"""Source-only checks for isolated sequence admission and actual evidence contract."""
import ast,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
HEADER=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioSlopeSequence.h').read_text()
GROUND=(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp').read_text()
HUD=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
PARSER=(Path(__file__).with_name('StudioSlopeSequenceEvidence.py')).read_text()

class Source(unittest.TestCase):
    def test_canonical_reviewed_mode_scope(self):
        for x in ('Parts.Num()<2','Parts.Num()>13','Mode<0||Mode>12','Part!=FString::FromInt(Mode)','Modes.Contains(Mode)','Modes[0]==0','Sequence-','StartupMode==0','StudioSlopeFaceWitness','StudioSeatWitness','StudioTransportSequence'):
            self.assertIn(x,HEADER)
        self.assertIn('!bSlopeLayerDiagnostic||!SlopeSequence::Scope',GROUND)
        self.assertIn('TEXT("StudioSlopeDiagnosticSequence=")',(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text())
        self.assertNotIn('TEXT("StudioSlopeDiagnosticSequence=")',(ROOT/'Source/UnwrittenLands/WildwoodStudio/StudioReviewedPreviewNative.cpp').read_text())
        self.assertIn('if(SurfaceReadback||HasMaterialBuffer||SlopeSequenceRequested)',HUD)
        self.assertIn('!FPaths::IsSamePath(FPaths::GetPath(Dir),TEXT("D:/UnwrittenLands/Tests"))',HUD)
    def test_existing_registered_mid_only_and_three_pose(self):
        self.assertIn('TInlineComponentArray<UGenesisTerrain*> TerrainComponents(Site)',HUD)
        self.assertIn('Terrain->GetOwner()!=Site||!Terrain->IsRegistered()||Terrain->GetNumSections()!=1',HUD)
        self.assertIn('MID!=SequenceMaterial.Get()',HUD)
        self.assertEqual(HUD.count('return StartSlopeSequence(TEXT('),3)
        self.assertIn('Moved<120.||!Grounded()',HUD)
        self.assertIn('actual_input=1 synthetic_reseat=0',HUD)
        self.assertIn('Walker->GetVelocity().Size2D()>1.',HUD)
        for pose,nxt in [('Wide',3),('Ground',5),('GroundShifted',7)]:
            self.assertIn(f'StartSlopeSequence(TEXT("{pose}"),{nxt})',HUD)
        self.assertIn('SequenceCompleted!=3*SlopeModes.Num()',HUD)
        self.assertIn('actual slope sequence baseline restore failed',HUD)
    def test_walk_endpoint_local_not_shadowed_by_pose_events(self):
        tree=ast.parse(PARSER)
        writes=[n for n in ast.walk(tree) if isinstance(n,ast.Name) and n.id=="end" and isinstance(n.ctx,ast.Store)]
        self.assertEqual(len(writes),1)
        self.assertIn("pose_end=select(raw,'STUDIO_SLOPE_SEQUENCE_POSE_END',pose)",PARSER)
        self.assertIn("B.close(B.vector(begin['pawn_world_cm']),end,2.)",PARSER)
    def test_independent_real_frame_and_complete_capture(self):
        for x in ('GFrameCounter<SequenceWriteFrame+8','CaptureReady.Poll(FString(TEXT("Slope"))+Suffix)','StudioGroundTextureReadback(FString(TEXT("CoverageSlope"))+Suffix,true)','SequenceEye,View->GetCameraLocation())>2.','SequencePawn,Walker->GetActorLocation())>2.','ActualBytes!=SequenceBytes','FScreenshotRequest::IsScreenshotRequested()','STUDIO_SLOPE_SEQUENCE_FRAME_REQUEST','STUDIO_SLOPE_SEQUENCE_FRAME_COMPLETE'):
            self.assertIn(x,HUD)
        ast.parse(PARSER)
        for x in ("rf>=wf+8","B.shot_proof(raw,'Slope',shot,'BaseColor',ev)","G.textures(raw,'Slope'+shot,'V1')","image.stat().st_size==int(c['bytes'])","im.size==(1280,720)","actual_native_render_qualified':False","pixel_material_association':False"):
            self.assertIn(x,PARSER)
if __name__=='__main__':unittest.main()
