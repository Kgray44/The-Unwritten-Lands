import pathlib,unittest,ast
R=pathlib.Path(__file__).resolve().parents[2]
class Curtain(unittest.TestCase):
    def test_owned_input_not_global_pause(self):
        s=(R/'Source/UnwrittenLands/UI/WayfinderStudioCurtain.cpp').read_text()
        k=(R/'Source/UnwrittenLands/Keybinds.cpp').read_text()
        for t in ('SetIgnoreMoveInput(true)','SetIgnoreLookInput(true)','SetIgnoreMoveInput(false)','SetIgnoreLookInput(false)','FlushPressedKeys','WildwoodStudioCurtainReview','WildwoodStudio::Visiting'):
            self.assertIn(t,s)
        self.assertNotIn('SetPause(',s);self.assertNotIn('ResetIgnoreMoveInput',s)
        self.assertIn('FieldHUD->StudioEntryBlocked()',k);self.assertIn('Params.Key!=EKeys::Escape',k)
    def test_actual_residency_and_fade(self):
        s=(R/'Source/UnwrittenLands/UI/WayfinderStudioCurtain.cpp').read_text()
        a=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp').read_text()
        t=(R/'Tools/StudioNative.py').read_text();ast.parse(t)
        for token in ('StudioArrivalResident','StudioGroundTextureReadback','StudioCurtainResidentFrame+180','StudioCurtainReadyStreak>=2','StudioCurtainReveal)/.45','STUDIO_CURTAIN_RELEASED'):
            self.assertIn(token,s)
        self.assertIn('STUDIO_CURTAIN_READY',t);self.assertIn('actual player curtain',t.lower())
        self.assertIn('RequestStudioVisualReadiness',a);self.assertIn('R.NumResidentClusters>=Threshold',a)
        self.assertIn('ComponentHasTag(TEXT("StudioNativeTree"))',a)
        self.assertNotIn('FlushRenderingCommands()',a)
if __name__=='__main__':unittest.main()
