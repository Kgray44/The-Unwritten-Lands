import unittest,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools/Verdant/Studio'))
from VendorGrassQualification import inventory,qualified_trial
PIN='a'*64
class Evidence(unittest.TestCase):
    def test_private_scope_union(self):
        root=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio'
        for n in ('StudioRoute.h','StudioWorld.cpp','StudioGroundNative.cpp','StudioSSSTrial.h','StudioShrubOpticalNative.cpp','StudioWaveActionPreviewNative.h','StudioControlledGustFrontNative.h','StudioDuffBedsScope.h'):
            self.assertIn('TEXT("StudioVendorGrassTrial")',(root/n).read_text(),n)
        text=(root/'StudioBermudaTrialNative.cpp').read_text().split('if(VendorGrass){',1)[1].split('Active=true;',1)[0]
        for flag in ('StudioBermudaNearTrial','StudioCanopyTransect','StudioWaveActionPreview','StudioPveGapSurvey','StudioHanamiSourceStudy'):
            self.assertIn('TEXT("'+flag+'")',text)
        self.assertIn('FParse::Param(Args,TEXT("StudioBermudaConformingSward"))||FParse::Param(Args,TEXT("StudioVendorGrassTrial"))',(root/'StudioSSSTrial.h').read_text())
        self.assertNotIn('TEXT("StudioBermudaConformingSward"),TEXT("StudioVendorGrassTrial"))',(root/'StudioSSSTrial.h').read_text())
        self.assertIn('SealCount=0',(root/'VendorGrassSources.h').read_text())
    def test_native_inventory_never_promotes(self):
        d=dict(status='PRIVATE_VENDOR_GRASS_NATIVE_INVENTORY_PENDING_ROOT_AND_RENDER',source_unchanged=True,root_roster_verified=False,rendered_motion=False,visual_acceptance=False,release_eligible=False,publication_authority=False,admission_sha256=PIN,content_manifest_sha256=PIN,
               dependency_edges={'/Game/A':['/Game/M']},materials={'/Game/M':{}},meshes={'/Game/A':dict(path='/Game/A.A',dimensions_cm=[1,2,3],native_lods=[dict(triangles=10,uv_channels=2)],materials=[dict(material='/Game/M')],native_nanite=True,preserve_area=True,actual_decoded_root_roster=False,actual_projection_measured=False,actual_rendering_qualified=False)})
        self.assertFalse(inventory(d)['/Game/A']['admitted']);d['rendered_motion']=True
        with self.assertRaises(ValueError):inventory(d)
    def test_actual_motion_not_optional(self):
        s=dict(status='PRIVATE_VENDOR_GRASS_SOURCE_READBACK_VERIFIED',native_scale=1,root_roster_count=3,projected_union_m2=.1,original_packages_unchanged=True,source_receipt_sha256=PIN)
        a={k:True for k in ('same_renderer','same_physical_route','same_world_digest','source_material_preserved','source_geometry_preserved','actual_living_air_owner','vendor_global_owner_disabled','all_roots_independent_terrain_contact','no_new_gameplay_collision','canonical_owner_unchanged','native_near_far_views','matched_calm_breeze_reverse','actual_root_stationary','actual_distinct_blade_tip_motion','wind_direction_reversal_visible','authored_contact_reversible','no_persistent_root_displacement','actual_full_texture_readback','actual_foliage_shader_path')}
        a.update(source_receipt_sha256=PIN,actual_registered_instances=1,root_rays=3,root_max_residual_m=.002,actual_renderer_performance_samples=120,matched_frame_sha256=[str(i)*64 for i in range(6)])
        self.assertFalse(qualified_trial(s,a)['release_eligible'])
        for k in ('actual_root_stationary','actual_distinct_blade_tip_motion','actual_living_air_owner','same_world_digest','vendor_global_owner_disabled'):
            b=dict(a);b[k]=False
            with self.subTest(k=k):
                with self.assertRaises(ValueError):qualified_trial(s,b)
        a['root_max_residual_m']=.009
        with self.assertRaises(ValueError):qualified_trial(s,a)
if __name__=='__main__':unittest.main()
