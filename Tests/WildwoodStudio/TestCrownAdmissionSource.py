from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
class CrownAdmissionSource(unittest.TestCase):
    def test_exact_bounded_native_asset_finish(self):
        s=(ROOT/'ForestArtNative.cpp').read_text(encoding='utf8')
        measure=s.split('bool MeasureNativeCrowns',1)[1].split('void RetireTile',1)[0]
        for t in ('Role::Spruce,Role::Aspen,Role::SpruceYoung,Role::AspenYoung','Loaded.Reserve(8)','Loaded.Num()!=8','TStrongObjectPtr<USkeletalMesh>','FSkinnedAssetCompilingManager::Get().FinishCompilation(Pending)','InspectSkin(Source.Asset.Get()','TEXT("finished")','if(!Eligible)return false','if(!Mature(K)){'):
            self.assertIn(t,measure)
        self.assertRegex(measure,r'if\(!Mature\(K\)\)\{[^}]*STUDIO_YOUNG_SOURCE[^}]*continue;\}')
        self.assertNotIn('FAssetCompilingManager::Get().FinishAllCompilation(',s)
        self.assertEqual(s.count('WindManager->FinishAllCompilation();'),1)
        helper=s.split('static bool FinishDynamicWindMetadata(',1)[1].split('static bool AdmitOakCohort',1)[0]
        for token in ('GetRegisteredManagers()','FName(TEXT("UE-DynamicWindMeshBoneData"))','if(WindManager)','if(!WindManager)','if(Meta.IsCompiling())','unrelated_finish=0'):
            self.assertIn(token,helper)
        self.assertEqual(s.count('if(Meta->IsCompiling()&&!FinishDynamicWindMetadata(*Meta,Error))return false;'),3)
        inspect=s.split('FSkinReadiness InspectSkin',1)[1].split('FString SkinFailure',1)[0]
        for t in ('IsCompiling()','if(Mesh&&!Out.Compiling)','IsNaniteEnabled()','GetResourceForRendering()','HasValidNaniteData()','ExactObjectPath','GetMaterials()','Bounds.IsValid','STUDIO_SKIN_ADMISSION'):
            self.assertIn(t,inspect)
        self.assertIn('Loaded&&ExactSource&&!Compiling&&AssetNanite!=0&&RenderData&&NaniteData&&Materials&&Bounds',s)
        self.assertIn('FStaticMeshCompilingManager::Get().FinishCompilation(Pending)',s)
        self.assertIn('if(!EnsureSkinReady(Art,Group.Kind,Group.Variant,Readiness))return Fail(Readiness)',s)
        self.assertIn('if(!EnsureScanReady(Art,Group.Kind,Group.Variant,Readiness))return Fail(Readiness)',s)
if __name__=='__main__':unittest.main()
