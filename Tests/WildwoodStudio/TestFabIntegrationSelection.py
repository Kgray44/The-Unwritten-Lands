import copy,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2];sys.path.insert(0,str(ROOT/'Tools/WildwoodStudio'))
from FabIntegrationSelection import select,stable_id
class Test(unittest.TestCase):
    def setUp(self):
        self.mesh='/Game/Megaplant_Library/Tree_Silver_Birch/SK_Fixture';self.mat='/Game/Megaplant_Library/Tree_Silver_Birch/M_Fixture'
        def item(p):return dict(path='Content/'+p.removeprefix('/Game/')+'.uasset',bytes=1,sha256='a'*64,matching_donors=['fixture'])
        self.stage=dict(stage_files=[item(self.mesh),item(self.mat)])
        x=dict(package=self.mesh,object=self.mesh+'.SK_Fixture',class_name='SkeletalMesh',matching_donors=['fixture'],hard_graph=dict(pristine=True),all_graph=dict(pristine=True))
        m=dict(package=self.mesh,object=x['object'],class_name='SkeletalMesh',status='ACTUAL_PRIMARY_REFERENCE_READBACK_PENDING_OPTICAL_AND_PHYSICAL',
               reference_bounds_cm=dict(dimensions=[600,500,2000],min_z=-4),slots=[dict(material=self.mat+'.M_Fixture')],
               native_wind_metadata_count=1,wind_enabled=True,branch_parent_count=10,trunk_group_count=1,wind_group_count=2,ground_cover=False)
        self.report=dict(status='ACTUAL_GROUPED_FAB_NATIVE_CLASSES_AND_REPRESENTATIVE_METADATA_PENDING_OPTICAL',source_packages_unchanged=True,release_eligible=False,
                  selected_families={'Tree_Silver_Birch':dict(primary_meshes=[x],representative_readbacks=[m],assembly_sources=[],instance_meshes=[])},
                  dependency_edges={self.mesh:dict(hard=[self.mat],soft=[]),self.mat:dict(hard=[],soft=[])})
        self.wrapper=dict(status='ACTUAL_GROUPED_FAB_NATIVE_INVENTORY_COMPLETE_PENDING_SPECIES_OPTICAL_AND_PHYSICAL',native_exit=0,staged_originals_unchanged=True,retention_before={},retention_after={},release_eligible=False,native_external_closure=[])
    def run_select(self):return select(self.report,self.stage,self.wrapper)
    def test_measured_primary_handoff_no_promotion(self):
        row=self.run_select()['candidate_rows'][0]
        self.assertTrue(row['status'].startswith('CANDIDATE'))
        self.assertEqual(len(row['native_hard_content_seals']),2)
        self.assertFalse(row['default_allowed']);self.assertIsNone(row['canonical_role_binding']);self.assertFalse(row['actual_motion_verified'])
        self.assertEqual(row['candidate_id'],stable_id(self.mesh,['fixture']))
    def test_no_metadata_or_wrong_source_holds(self):
        self.report['selected_families']['Tree_Silver_Birch']['representative_readbacks'][0]['wind_enabled']=False
        self.assertIn('actual_woody_branch_metadata_not_qualified',self.run_select()['candidate_rows'][0]['holds'])
        self.stage['stage_files'][1]['matching_donors']=['other'];self.assertTrue(any(x.startswith('missing_or_mixed_hard:') for x in self.run_select()['candidate_rows'][0]['holds']))
    def test_missing_soft_never_promotes(self):
        self.report['dependency_edges'][self.mesh]['soft']=['/Game/unverified']
        row=self.run_select()['candidate_rows'][0];self.assertIn('all_dependency_graph_incomplete',row['holds'])
    def test_assembly_not_fabricated_mesh(self):
        self.report['selected_families']['Plant_Bracken_Fern']=dict(primary_meshes=[],representative_readbacks=[],instance_meshes=[{}],assembly_sources=[dict(package='/Game/PVE',object='/Game/PVE.PVE',class_name='ProceduralVegetation',matching_donors=['fixture'],hard_graph={},all_graph={})])
        f=next(f for f in self.run_select()['families'] if f['family']=='Plant_Bracken_Fern')
        self.assertEqual(f['route'],'NEEDS_NATIVE_VARIANT_AUTHORING');self.assertEqual(f['primary_variant_count'],0)
if __name__=='__main__':unittest.main()
