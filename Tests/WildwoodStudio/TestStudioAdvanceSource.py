import ast,pathlib,unittest
R=pathlib.Path(__file__).resolve().parents[2]
class Advance(unittest.TestCase):
    def test_actual_prior_and_additive_author_pins(self):
        s=(R/'Tools/StudioAdvanceCopy.py').read_text();ast.parse(s)
        for token in ('99872960266d999bafd6e8e2bc94dc267f58a82ea48e69ba488f660ea05f4584','583650d8b37ec0d7daf357b6beee579e71042c1e586e353c60b8e6445bf13691','REJECTED_VISUAL_REVIEW','verified_assets','S.source_identity(BASE,work)','previous_copy_receipt_sha256','studio-copy.before.json','ground-author-receipt.json','M_WildwoodStudioGround.uasset','MI_WildwoodStudioGround.uasset','with P.lock(\'worker\')'):
            self.assertIn(token,s)
        self.assertNotIn('shutil.rmtree(',s)
    def test_trial_explicit_actual_ground_receipt_and_readback(self):
        s=(R/'Tools/StudioNative.py').read_text();ast.parse(s)
        for token in ('--ground-trial-receipt','Exact approved additive ground-author receipt','Verified authored ground package changed','ground_texture_readback','Settled ground texture actual imported/resource/readback unresolved','nanite_residency','--reuse-native-attempt'):
            self.assertIn(token,s)
        self.assertIn('ObserveGroundTextures',(R/'Source/UnwrittenLands/WildwoodStudio/StudioGroundNative.cpp').read_text())
if __name__=='__main__':unittest.main()
