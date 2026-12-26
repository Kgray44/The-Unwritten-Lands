import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class BrackenSharedWind(unittest.TestCase):
    def test_private_roster_count_is_same_as_actual_admit(self):
        t=(R/"StudioBrackenNearNative.h").read_text()
        self.assertIn("return BrackenNearScope()?int32(UE_ARRAY_COUNT(BrackenNearPrivate::Rows)):0;",t)
        self.assertIn("Variants.Num()==AssetCount()",t)
        self.assertIn("Variants.Num()==1&&Variants.Contains(3u)",t)
        self.assertIn("SourceRead(Mesh,S)||!Wind.AdmitAsset(*Mesh,Error)",t)
    def test_provider_does_not_drop_original_identity_or_capacity_gate(self):
        t=(R/"ForestArtNative.cpp").read_text()
        self.assertIn("BrackenSources=BrackenNearNative::AssetCount()",t)
        self.assertIn("TotalExpected=Expected+YoungSources+BrackenSources+BCSources",t)
        self.assertIn("Assets.Num()!=TotalExpected",t)
        self.assertIn("STUDIO_WIND_PROVIDER_ROSTER_FAIL",t)
        for gate in ("OwnerWorld.Get()!=&World","!Prior.IsSet()","Exact->Get()!=&Mesh","Mode->GetInt()!=0","!Provider->UsesSkeletonBatching()","!Provider->IsEnabled()","WildwoodStudio::WindBudget::CardinalPoses","!Budget.Add(uint32(Bones),Poses)"):
            self.assertIn(gate,t)
if __name__=="__main__":unittest.main()
