from pathlib import Path
import sys,unittest,tempfile,json
from unittest.mock import patch
R=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(R/'Tools'))
import StudioLocalPreview as L
from ArtEvidence import source,LIMITS
class LocalPreview(unittest.TestCase):
    def test_actual_profile_seed_no_overwrite(self):
        with tempfile.TemporaryDirectory(dir=R) as folder:
            root=Path(folder);p=L.seed_settings(root,'Windows',1280,720);before=p.read_bytes()
            self.assertIn(b'Hardware=1\nLumen=1\nSun=0\nFog=0',before)
            self.assertIn(b'[/Script/Engine.GameUserSettings]',before)
            with self.assertRaises(RuntimeError):L.seed_settings(root,'Windows',2560,1600)
            self.assertEqual(p.read_bytes(),before)
    def test_exact_cook_roster_only(self):
        with tempfile.TemporaryDirectory(dir=R) as folder:
            root=Path(folder);work=root/'Project';work.mkdir()
            prefix='Content/Foundry/StudioCC0/'
            meshes={prefix+f'fixture/StaticMeshes/mesh_{i}.uasset' for i in range(28)}
            alternates={prefix+f'dead_tree_trunk_02/StaticMeshes/dead_tree_trunk_02_2k_dead_tree_trunk_02_LOD{i}.uasset' for i in (1,2,3)}
            materials={prefix+f'fixture/Materials/m_{i}.uasset' for i in range(6)}
            textures={prefix+f'fixture/Textures/t_{i}.uasset' for i in range(22)}
            rows=[]
            for name in sorted(meshes|alternates|materials|textures):
                p=work/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(b'fixture');rows.append({'package':name,'bytes':7,'sha256':L.sha(p)})
            rec=root/'transfer.json'
            rec.write_text(json.dumps({'status':'PRIVATE_CC0_ASSET_COPY_PASS_RUNTIME_UNQUALIFIED','runtime_registered':False,'publication_authority':False,'target_project':str(work),'mesh_count':31,'candidate_lod0_count':28,'catalogue_alternate_lod_count':3,'private_files':rows,'byte_count':148403814}))
            pin=L.sha(rec);record={'repair':{'cc0_transfer':{'receipt':str(rec),'sha256':pin}}}
            names={'/Game/'+n.removeprefix('Content/').removesuffix('.uasset') for n in meshes}
            with patch.object(L,'CC0_PIN',pin):
                selected,proof=L.verify_cc0(record,work,lambda a,b:b,names)
                self.assertEqual(len(selected),56);self.assertEqual(proof['verified_files'],59)
                self.assertFalse(any('dead_tree_trunk_02_LOD' in p for p in selected))
                (work/next(iter(textures))).write_bytes(b'changed')
                with self.assertRaises(RuntimeError):L.verify_cc0(record,work,lambda a,b:b,names)
    def test_actual_renderer_not_requested_flag(self):
        data='STUDIO_LOCAL_PREVIEW policy=V1 cc0=1 ground_art=0 experimental_ground=0 private_journey=1\nSTUDIO_GROUND mode=private_height_blend_trial admitted=1 actual=MI_WildwoodStudioGround\n'
        data+=''.join(f'STUDIO_CC0_SOURCE role={role} variant={v} source={source(role,v)}\n' for role in range(14,20) for v in range(LIMITS[role]))
        data+='STUDIO_LOCAL_PREVIEW_RENDERER stage=ArrivalSettled rt=1 rt_enabled=1 hwgi=1 gi=1 vsm=1 rt_sun=0 volume=1 component_volume=1\nSTUDIO_CC0_PRODUCTION_TEXTURES stage=ArrivalSettled materials=6 source=22 ready=22 full_2k=1\n'
        self.assertEqual(L.inspect_runtime(data,['ArrivalSettled'],1)['profile'],L.PROFILE)
        for bad in (data.replace('hwgi=1','hwgi=0'),data.replace('ready=22','ready=21'),data+'STUDIO_GROUND_ART_TRIAL admitted=13'):
            with self.assertRaises(RuntimeError):L.inspect_runtime(bad,['ArrivalSettled'],1)
    def test_local_review_samples_every_render_frame(self):
        review=(R/'Source/UnwrittenLands/UI/WayfinderStudioReview.cpp').read_text()
        ready=(R/'Source/UnwrittenLands/WildwoodStudio/StudioCaptureReadiness.h').read_text()
        self.assertIn('ReviewInterval=WildwoodStudio::LocalPreviewCommandScope()?0.f:.1f',review)
        self.assertIn('CreateUObject(this,&AWayfinderHUD::StudioReviewStep),ReviewInterval)',review)
        self.assertIn('Now<StudioReviewAt||FScreenshotRequest::IsScreenshotRequested()',review)
        self.assertIn('StudioReviewAt=Now+.9',review)
        self.assertIn('StudioResidentFrame+180',review)
        self.assertIn('!LocalCapture.Poll(GroundStage)',review)
        self.assertIn('Frame+1==GFrameCounter',ready)
        self.assertIn('if(Consecutive<8)return false;',ready)
    def test_integrated_experimental_flags_rejected_by_normal_preview(self):
        route=(R/'Source/UnwrittenLands/WildwoodStudio/StudioRoute.h').read_text()
        scope=route.split('inline bool LocalPreviewCommandScope()',1)[1].split('FString Value;',1)[0]
        for flag in ('StudioLitterDrifts','StudioCanopyGroundResponse','StudioGrassSwardPilot','StudioGrassSwardLush','StudioGroundAccentMotion','StudioGrassBoundsWitness','StudioGrassTightBounds',
                     'StudioSteepSlopeMaterial','WildwoodStudioWaterOpticsV2Trial','WildwoodStudioWaterOpticsV3Trial','StudioHighlightContrastWitness','StudioHighlightContrastTrial','StudioDirectKeyWitness','StudioDirectKeyTrial','StudioCanopyTransect','StudioCanopyPlanPrefetch','StudioCanopyStreamWitness','StudioSteepSlopeMaterialV2','StudioSlopeFaceWitness','StudioRockShelfReliefTrial'):
            self.assertIn('TEXT("'+flag+'")',scope)
        self.assertIn('if(FParse::Param(Args,Flag))return false;',scope)
    def test_source_scope_and_native_cook(self):
        src=R/'Source/UnwrittenLands/WildwoodStudio'
        route=(src/'StudioRoute.h').read_text();forest=(src/'ForestArtNative.cpp').read_text();ground=(src/'StudioGroundNative.cpp').read_text();world=(src/'StudioWorld.cpp').read_text()
        self.assertIn('StudioPlayerProfile',route);self.assertIn('StudioGroundArtTrial',route);self.assertIn('StudioSlopePockets',route);self.assertIn('StudioWoodOcclusionTrial',route)
        self.assertIn('if(WildwoodStudio::LocalPreviewCommandScope())return true;',forest)
        self.assertIn('LocalPreviewCommandScope()||FParse::Param(Args,TEXT("WildwoodStudioGroundTrial"))',ground)
        self.assertIn('LayeredGround?FLinearColor(V.Moisture,V.Canopy,V.Rock,V.Exposure)',world)
        pkg=(R/'Tools/StudioPackage.py').read_text();self.assertIn('PackageListFile=',pkg);self.assertIn('NeverCookListFile=',pkg);self.assertIn('Four total retained/staged packages already occupied; no deletion authorized',pkg)
        self.assertIn('STUDIO_LOCAL_PLAYABLE_V1_HWGI_VSM',(R/'Tools/PlayStudioPackage.ps1').read_text())
        self.assertNotIn('StudioGroundArtTrialReceipt',(R/'Tools/PlayStudioPackage.ps1').read_text())
if __name__=='__main__':unittest.main()
