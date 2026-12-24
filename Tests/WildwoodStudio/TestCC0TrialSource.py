import re,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class TrialSource(unittest.TestCase):
    def test_actual_catalog_shape_and_owner_scope(self):
        base=ROOT/"Source/UnwrittenLands/WildwoodStudio"
        cat=(base/"StudioCC0TrialCatalog.h").read_text()
        trial=(base/"StudioCC0TrialNative.h").read_text()
        world=(base/"StudioWorld.cpp").read_text()
        self.assertIn("CC0TrialSourceCount=28",cat)
        self.assertEqual(cat.count('TEXT("/Game/Foundry/StudioCC0/'),56)
        self.assertNotIn("LOD1.",cat)
        for token in ("Medium?4:1","ReadNearestSeat","ParentId","Mesh->GetMaterial(M)!=Material","SetForceMipLevelsToBeResident(45.f)","GetNumResidentMips()==T->GetNumMips()","Material->GetUsedTextures(Used)","Textures.Num()==22","FParse::Param(Args,TEXT(\"StudioCC0AssetsReview\"))","ECollisionEnabled::NoCollision"):
            self.assertIn(token,trial)
        self.assertIn("ReadyGround&&CC0Ready",world)
        self.assertIn("Run.CC0Trial.Active?&Run.CC0Trial.ContactGroups:nullptr",world)
    def test_driver_source_fails_closed(self):
        code=(ROOT/"Tools/StudioNative.py").read_text()
        for token in ("--cc0-trial-receipt","Private CC0 appearance requires layered ground and actual curtain route","StudioCC0AssetsReview","Private CC0 package changed","inspect_cc0(raw,sealed"):
            self.assertIn(token,code)
if __name__=="__main__":unittest.main()
