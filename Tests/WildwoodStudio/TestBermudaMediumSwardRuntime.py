import unittest
from pathlib import Path
from BermudaMediumSwardEvidence import inspect,search_diagnostics
from BermudaMediumSwardPrivateApproval import header,RUNTIME
PIN='a'*64;I='0000000000000001'
DOC={'parts':[{'roots':[0,1],'triangles':10},{'roots':[0],'triangles':8}]}
ROUTE={'transect':{'residents':{i:{'xy':'0,0'} for i in range(5)}}}
FIX=f'''STUDIO_MEDIUM_SWARD_BEGIN source={PIN} alternatives=2 near_units=4 near_roots=16384 near_triangles=120000 max_new_fit_per_refresh=1 max_new_draw_per_refresh=1 native_scale=1 original_canonical=1 no_far_replacement=1 optical_cover=0
STUDIO_MEDIUM_SWARD_BUFFER variant=0 triangles=10 vertices=20 roots=2 bottoms=2 original_ordinal_denominator=4096 corner_owner=1 uv_error_m=0.0000001 bottom_error_m=0.0000001 actual_cpu_render_buffer=1 source_root_separation_m=.008 optical_motion=0
STUDIO_MEDIUM_SWARD_BUFFER variant=1 triangles=8 vertices=12 roots=1 bottoms=1 original_ordinal_denominator=4096 corner_owner=1 uv_error_m=0.0000001 bottom_error_m=0.0000001 actual_cpu_render_buffer=1 source_root_separation_m=.008 optical_motion=0
STUDIO_MEDIUM_SWARD_DISCOVER tile=0,0 candidates=2 canonical_neighbors=9 plan_ms=0.1 no_owner_mutation=1
STUDIO_MEDIUM_SWARD_FIT tile=0,0 id={I} variant=0 habitat_rejected=0 fit_rejected=0 clearance_rejected=0 projected_spacing_rejected=0 accepted=1 actual_root_samples=4 fit_ms=0.2 native_scale=1
STUDIO_MEDIUM_SWARD_TRANSFORM id={I} translation_cm=100,100,100 rotation=0,0,0,1 actual_registered=1 scale=1
STUDIO_MEDIUM_SWARD_INSTANCE tile=0,0 id={I} variant=0 x_m=1 y_m=1 z_m=1 yaw=0 fit_max_m=0 roots=2 triangles=10 actual_nominal_bottom_rays=4 max_collision_ray_cm=0.1 query_hit=0 collision=0 nav=0 overlap=0 scale=1 exact_material=1 registration_ms=0.3
STUDIO_MEDIUM_SWARD_ROOT_INDEX actual_instances=1 actual_nominal_bottom_points=4 root_separation_m=.008 across_resident_cells=1 actual_instance_transform=1 check_ms=0.4
STUDIO_MEDIUM_SWARD_RESIDENCY units=1 roots=2 triangles=10 desired=1 pending=0 new_draws=1 no_owner_mutation=1 optical_cover=0
'''+''.join(f'STUDIO_CANOPY_TRANSECT_SHOT sample={i} actual=1\n' for i in range(5))+f'STUDIO_MEDIUM_SWARD_RETIRE id={I} variant=0 actual=1\n'
class TestMediumRuntime(unittest.TestCase):
    def test_complete_source_only_fixture(self):self.assertEqual(inspect(FIX,ROUTE,DOC,PIN)['actual_unique_cells'],1)
    def test_block_partial_or_negative(self):
        for old,new in [('actual_nominal_bottom_rays=4','actual_nominal_bottom_rays=2'),('actual_cpu_render_buffer=1','actual_cpu_render_buffer=0'),('actual_nominal_bottom_points=4','actual_nominal_bottom_points=2'),('new_draws=1','new_draws=2'),('actual=1\n','actual=0\n'),('actual_registered=1','actual_registered=0'),('projected_spacing_rejected=0 accepted=1','projected_spacing_rejected=1 accepted=0')]:
            with self.subTest(old=old):
                with self.assertRaises(RuntimeError):inspect(FIX.replace(old,new),ROUTE,DOC,PIN)
    def test_exact_search_diagnostic(self):
        raw=FIX.replace('plan_ms=0.1 no_owner_mutation=1','plan_ms=0.1 no_owner_mutation=1 centers=5 habitat_rejected=1 clearance_rejected=1 rim_rejected=1').replace('fit_ms=0.2 native_scale=1','fit_ms=0.2 native_scale=1 attempted_root_samples=4 attempted_rim_samples=8 fit_stage=10 residual_low_m=-.001 residual_high_m=.001')
        result=search_diagnostics(raw,DOC);self.assertEqual(result['attempted_root_samples'],4);self.assertEqual(result['totals']['rim_rejected'],1)
        for bad in (raw.replace('centers=5','centers=6'),raw.replace('attempted_root_samples=4','attempted_root_samples=0'),raw.replace('fit_stage=10','fit_stage=9'),raw.replace('residual_high_m=.001','residual_high_m=.05')):
            with self.assertRaises(RuntimeError):search_diagnostics(bad,DOC)
        failed=raw.replace('fit_rejected=0 clearance_rejected=0 projected_spacing_rejected=0 accepted=1 actual_root_samples=4','fit_rejected=1 clearance_rejected=0 projected_spacing_rejected=0 accepted=0 actual_root_samples=0').replace('attempted_rim_samples=8 fit_stage=10 residual_low_m=-.001 residual_high_m=.001','attempted_rim_samples=8 fit_stage=9 residual_low_m=-.01 residual_high_m=.01')
        self.assertEqual(search_diagnostics(failed,DOC)['stage_counts']['9'],1)
    def test_private_header_format_only(self):
        doc={'files':[dict(package=p,sha1='0'*40) for p in sorted(RUNTIME)],'parts':[{'variant':0,'triangles':10,'static_radius_m':.5,'clearance_radius_m':.503,'roots':[{'ordinal':0,'nominal_m':[0,0],'actual_bottom_m':[[0,0]]}]}]}
        text=header(doc,b'fixture');self.assertIn('SealCount=10',text);self.assertIn('Data.Part[0]={0,10,0.5,',text);self.assertIn('{0,{0,0,0,0}},',text)
    def test_source_scope(self):
        root=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio';s=(root/'StudioBermudaTrialNative.cpp').read_text();h=(root/'BermudaMediumSwardSources.h').read_text();route=(root/'StudioRoute.h').read_text()
        for v in ['ReadNativeAlternativeBuffer<G::RootDenominator>','MediumProjectedRoots(Part,Pose(Seat.Pose))','MediumProjectedRoots(MediumData.Part[S.Variant],T,&Index)','2*S.Roots','StudioBermudaMediumSwardRuntimeAdmission.json','MediumCandidates.Remove(A);MediumSeats.Remove(A);MediumTried.Remove(A)']:self.assertIn(v,s)
        self.assertIn('SealCount=0',h);self.assertIn('Source(){return {};}',h);self.assertIn('StudioBermudaMediumSward',route)
        self.assertIn('attempted_root_samples=%u attempted_rim_samples=%u fit_stage=%u',s);self.assertIn('MediumDiscoveries>=G::MaxDiscoveryTilesPerRefresh',s)
        pilot=(root/'BermudaMediumSwardPilot.h').read_text();self.assertIn('SearchSpacingM=SpacingM/2.',pilot);self.assertIn('M::FitAtChecked(Rim',pilot);self.assertIn('MaxDiscoveryTilesPerRefresh=2',pilot)
        self.assertIn('if(MediumSward&&(MeasuredPacking||MicroPacking||OrganicBeds||FeatheredBeds',s)
        self.assertIn('if(MediumSward){if(!AdvanceMedium',s);self.assertIn('max_new_fit_per_refresh=1 max_new_draw_per_refresh=1',s)
if __name__=='__main__':unittest.main()
