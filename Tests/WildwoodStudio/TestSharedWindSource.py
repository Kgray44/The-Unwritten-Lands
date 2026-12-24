import unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/WildwoodStudio"
class SharedWind(unittest.TestCase):
    def test_world_owned_shared_provider_and_exact_asset_admission(self):
        n=(R/"ForestArtNative.cpp").read_text();h=(R/"ForestArtNative.h").read_text();w=(R/"StudioWorld.cpp").read_text()
        self.assertEqual(n.count("NewObject<UTransformProviderData>"),1)
        for x in ("NewObject<UTransformProviderData>(&World,Type","SharedProvider.Reset(Provider)","Provider->UsesSkeletonBatching()","GetUniqueAnimationCount(&Mesh)","Wind.ProviderFor(*Owner.GetWorld(),*Art)","Batch->GetTransformProvider()!=Provider","Assets.Add(Mesh.GetUniqueID()","Exact->Get()!=&Mesh","OwnerWorld.Get()!=&World","GetAssetUserData<UDynamicWindSkeletalData>","SKINNING_BUFFER_TRANSFORM_OFFSET_MAX"):
            self.assertIn(x,n)
        self.assertIn("TStrongObjectPtr<UObject> SharedProvider",h);self.assertIn("TMap<uint32,TStrongObjectPtr<UObject>> Assets",h)
        self.assertIn("BuildTile(Owner,Parent,Plan,*Tile,Error,Run.WindMode)",w)
        self.assertLess(w.index("ForestArt::RetireTile(*this,*Pair.Value)"),w.index("StudioRun->WindMode.End()"))
        self.assertIn("Assets.Empty();SharedProvider.Reset();OwnerWorld.Reset()",n)
    def test_preserve_native_mesh_yaw_lod_and_actual_readback(self):
        n=(R/"ForestArtNative.cpp").read_text()
        for x in ("HasValidNaniteData()","SetSkinnedAssetAndUpdate(Art)","Transform(P,Bounds,true)","Anim.Init(0,Poses.Num())","SetCullDistances(17000,23000)","STUDIO_WIND_BATCH","STUDIO_WIND_ADMISSION","Row.Providers.Num()","Provider->GetUniqueID()"):
            self.assertIn(x,n)
        self.assertNotIn("NewObject<UTransformProviderData>(Batch",n)
if __name__=="__main__":unittest.main()
