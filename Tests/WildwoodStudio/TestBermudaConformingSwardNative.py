import unittest
from pathlib import Path
from BermudaConformingSwardEvidence import inspect
PIN='a'*64;I='0000000000000001'
APPROVAL={'parts':[{'roots':[0,1],'triangles':16},{'roots':[0],'triangles':8}]}
ROUTE={'transect':{'residents':{i:{'xy':'0,0'} for i in range(5)}}}
FIX=f"""STUDIO_CONFORMING_SWARD_BEGIN source={PIN} alternatives=2 near_units=4 near_roots=16384 near_triangles=120000 max_new_fit_per_refresh=1 max_new_draw_per_refresh=1 native_scale=1 original_canonical=1 no_far_replacement=1 optical_motion=0
STUDIO_CONFORMING_SWARD_SOURCE variant=0 roots=2 triangles=16 vertices=20 exact_corner_owner=1 source_uv0=1 source_uv1_uv2=1 source_basis_color=1
STUDIO_CONFORMING_SWARD_SOURCE variant=1 roots=1 triangles=8 vertices=10 exact_corner_owner=1 source_uv0=1 source_uv1_uv2=1 source_basis_color=1
STUDIO_CONFORMING_SWARD_PLAN tile=0,0 id={I} variant=0 source_roots=2 accepted=2 triangles=16 habitat_rejected=0 clearance_rejected=0 nominal_residual_rejected=0 spacing_rejected=0 budget_rejected=0 plan_ms=1 native_scale=1
STUDIO_CONFORMING_SWARD_COMPONENT id={I} registered=1 exact_mesh=1 exact_material=1 collision=0 nav=0 overlap=0 pawn_response=0 visibility_response=0 scale_unit=1 rotation_identity=1 origin_exact=1 origin_error_cm=.0001
STUDIO_CONFORMING_SWARD_BUFFER_LAYOUT id={I} cpu_art=1 cpu_pos=1 cpu_uv=1 cpu_index=1 full_uv=1 high_basis=1 native_uv_channels=8 expected_uv_channels=8 uv_vertices=20 pos_vertices=20 color_vertices=20 color_data=1 expected_vertices=20 triangles=16 expected_triangles=16 sections=1
STUDIO_CONFORMING_SWARD_BUFFER_ATTRIBUTES id={I} source_uv_channels=3 native_uv_channels=8 padding_zero=1 exact_indices=1 exact_colors_sign=1 exact_root_uv=1 pos_error_cm=.0001 uv_error=.0000001 basis_error=.001 pass=1
STUDIO_CONFORMING_SWARD_ROOT id={I} ordinal=0 nominal_m=0.1,0.1 bottom_m=0.1,0.1,1 nominal_residual_m=.001 actual_mesh_buffer=1 actual_rays=2
STUDIO_CONFORMING_SWARD_ROOT id={I} ordinal=1 nominal_m=0.2,0.2 bottom_m=0.2,0.2,1.1 nominal_residual_m=.001 actual_mesh_buffer=1 actual_rays=2
STUDIO_CONFORMING_SWARD_INSTANCE id={I} tile=0,0 center_m=0.15,0.15 roots=2 triangles=16 vertices=20 actual_nominal_bottom_rays=4 bottom_error_cm=.01 nominal_error_cm=.02 pos_error_cm=.0001 uv_error=.0000001 basis_error=.001 full_precision_uv=1 high_precision_basis=1 actual_registered=1 exact_material=1 query_hit=0 collision=0 nav=0 overlap=0 native_scale=1 registration_ms=5
STUDIO_CONFORMING_SWARD_ROOT_INDEX instances=1 actual_nominal_bottom_points=4 root_separation_m=.008 registered_render_buffer=1 check_ms=1
STUDIO_CONFORMING_SWARD_RESIDENCY units=1 roots=2 triangles=16 no_owner_mutation=1 optical_motion=0
"""+''.join(f'STUDIO_CANOPY_TRANSECT_SHOT sample={i} actual=1\n' for i in range(5))+f'STUDIO_CONFORMING_SWARD_RETIRE id={I} roots=2 triangles=16 actual=1\n'
class TestConforming(unittest.TestCase):
    def test_actual_shape(self):
        out=inspect(FIX,ROUTE,APPROVAL,PIN);self.assertEqual(out['peak_roots'],2);self.assertFalse(out['visual_acceptance'])
    def test_reject_negative(self):
        for a,b in [('actual_nominal_bottom_rays=4','actual_nominal_bottom_rays=3'),('native_uv_channels=8','native_uv_channels=3'),('padding_zero=1','padding_zero=0'),('exact_root_uv=1','exact_root_uv=0'),('origin_exact=1','origin_exact=0'),('full_precision_uv=1','full_precision_uv=0'),('actual_nominal_bottom_points=4','actual_nominal_bottom_points=3'),('nominal_m=0.2,0.2 bottom_m=0.2,0.2,1.1','nominal_m=0.1,0.1 bottom_m=0.1,0.1,1.1'),('nominal_residual_m=.001','nominal_residual_m=.009'),('triangles=16 vertices=20 actual_nominal','triangles=15 vertices=20 actual_nominal')]:
            with self.subTest(a=a):
                with self.assertRaises(RuntimeError):inspect(FIX.replace(a,b),ROUTE,APPROVAL,PIN)
    def test_source_scope(self):
        root=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio';s=(root/'StudioBermudaTrialNative.cpp').read_text()
        for k in ('StudioBermudaConformingSward','ConformingSward&&RigidMedium','WayfinderTest-Studio-Coverage-Bermuda-ConformingSward-','LOD.bUseFullPrecisionUVs=true','Params.bCommitMeshDescription=false','Params.bMarkPackageDirty=false','ReadConformingBuffer(*Art,MeshData','actual_nominal_bottom_rays','Surface.LineTraceComponent','ConformingIndexDirty','ConformingInvalid.Add(K)','Conforming::Build','DecodeConformingSource','for(int32 I=0;I<IX.Num();++I)Indices.push_back(IX[I])','UVs.SetNumChannels(MAX_STATIC_TEXCOORDS)','UVs.Set(I,Channel,FVector2f::ZeroVector)','stage=uv_padding','STUDIO_CONFORMING_SWARD_BUFFER_LAYOUT'):self.assertIn(k,s)
        self.assertNotIn('for(uint32 I:IX)',s)
        self.assertIn('StudioBermudaConformingSward',(root/'StudioRoute.h').read_text())
if __name__=='__main__':unittest.main()
