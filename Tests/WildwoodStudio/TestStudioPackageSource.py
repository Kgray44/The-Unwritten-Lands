import ast,pathlib,unittest,tempfile,re
R=pathlib.Path(__file__).resolve().parents[2]
class StudioPackage(unittest.TestCase):
    def test_development_only_actual_route(self):
        s=(R/'Source/UnwrittenLands/UI/WayfinderStudioReview.cpp').read_text()
        h=(R/'Source/UnwrittenLands/UI/WayfinderHUD.h').read_text()
        u=(R/'Source/UnwrittenLands/UI/WayfinderHUD.cpp').read_text()
        self.assertIn('#if UE_BUILD_DEVELOPMENT',s)
        self.assertEqual(s.count('void AWayfinderHUD::StartStudioReview()'),1)
        self.assertIn('FApp::IsUnattended()',s)
        self.assertIn('TEXT("RenderOffscreen")',s)
        self.assertIn('WayfinderTest-Studio-',s)
        self.assertIn('StudioReviewIndex',h)
        self.assertIn('#elif UE_BUILD_DEVELOPMENT\n    StartStudioReview();',u)
        self.assertIn('STUDIO_REVIEW_LOCAL PASS',s)
    def test_capacity_counts_private_stages(self):
        s=(R/'Tools/StudioPackage.py').read_text(encoding='utf-8-sig')
        tree=ast.parse(s); fn=next(n for n in tree.body if isinstance(n,ast.FunctionDef) and n.name=='capacity')
        class MockRetention:
            regular=staticmethod(lambda p:None)
            inventory=staticmethod(lambda root:{i:{} for i in range(3)})
        def require(ok,why):
            if not ok:raise RuntimeError(why)
        ns={'Retention':MockRetention,'require':require,'re':re}
        exec(compile(ast.Module(body=[fn],type_ignores=[]),'<capacity>','exec'),ns)
        with tempfile.TemporaryDirectory(dir=R) as d:
            root=pathlib.Path(d); packages=root/'StudioPackages'; packages.mkdir()
            self.assertEqual(ns['capacity'](root,packages)['normal'],[0,1,2])
            a=packages/'0123456789ab-first';a.mkdir()
            with self.assertRaises(RuntimeError):ns['capacity'](root,packages)
            self.assertEqual(ns['capacity'](root,packages,own=a)['studio'],[a.name])
    def test_exact_private_acceptance_and_actual_packaged_game(self):
        s=(R/'Tools/StudioPackage.py').read_text(encoding='utf-8-sig')
        for token in ('STUDIO_PRIVATE_LOCAL_PACKAGE_ONLY','editor_route_sha256','editor_coverage_sha256','reviewed_images','licensed_sources','with P.lock(\'worker\')','with P.lock(\'registry\')','Retention.manifest(stage)','proof=inspect(log,profile,commit,editor_stamp,ec,ground_profile==\'height_blend\',curtain_review=True,production=True,spatial_layers=True,geology_layers=True)','Cooked world identity differs','LOCAL_PRIVATE_PACKAGE_PASS_PENDING_VISUAL_REVIEW','normal_pointers_unchanged'):
            self.assertIn(token,s)
        self.assertIn('driver_only_delta',s)
        self.assertIn('Exact cooked loose ground contact source missing',s)
        self.assertIn('Private key/sky diagnostic is not a production package profile',s)
        self.assertIn('cooked_palette(native_text',s)
        self.assertIn('Every exact cooked art/material package must resolve in both actual visits',s)
        self.assertIn('STUDIO_COOKED_ASSET',(R/'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp').read_text())
        self.assertNotIn('shutil.rmtree(',s)
        self.assertNotIn('LanternPrivate.cook_args(',s)
        p=(R/'Tools/PlayStudioPackage.ps1').read_text(encoding='utf-8-sig')
        self.assertIn('OWNER_VISUAL_REVIEWED_LOCAL_PREVIEW',p)
        self.assertIn('StudioPlayerProfile',p)
        self.assertNotIn('latest.json',p)
if __name__=='__main__':unittest.main()
