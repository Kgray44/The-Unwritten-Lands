import unittest
from pathlib import Path
from DuffFootEvidence import inspect
A='0123456789abcdef';B='1111111111111111'
FIX=f'''STUDIO_DUFF_FOOT_REGISTER group=1 index=2 id={A} bed={B} code=401 exact_ordered_pose=1
STUDIO_COVERAGE_LOCAL PASS regions=6 diagnostic_relocations=1 local_walks=6 close_ground=6
STUDIO_DUFF_FOOT_TARGET attempt=1 group=1 index=2 target_cm=1,2,3 origin_cm=1,2,3 dry_capsule=1 required_cm=100 samples=4 no_relocation=1
STUDIO_DUFF_FOOT_INPUT attempt=1 group=1 index=2 normal_w=1
STUDIO_DUFF_FOOT_MOVE group=1 index=2 id={A} bed={B} code=401 serial=17 actual_sole=1 sole_cm=1,2,3 distance_cm=8 speed=150 proxy_registered=1 source_hidden=1 exact_mesh_material=1 collision=0
STUDIO_LIFE_SOLE serial=17 side=1 physical=1 speed=150 landing=0
STUDIO_DUFF_FOOT_SETTLE group=1 index=2 id={A} bed={B} code=401 actual_original=1 end_delta_cm=2 peak_actual_proxy_cm=4 qualified=1
STUDIO_DUFF_FOOT_WALK attempt=1 group=1 index=2 actual_walk_cm=100 grounded=1 selected_id_settled=1 actual_input=1 no_relocation=1
STUDIO_DUFF_FOOT_COMPLETE attempts=1 target_actual_settled=1 no_relocation=1 actual_input=1 visual_review_pending=1'''
class EvidenceTests(unittest.TestCase):
    def test_join(self):self.assertEqual(inspect(FIX)['stable_id'],A)
    def test_wrong_id(self):
        with self.assertRaises(RuntimeError):inspect(FIX.replace(f'id={A} bed={B} code=401 serial',f'id={B} bed={B} code=401 serial'))
    def test_missing_physical_sole(self):
        with self.assertRaises(RuntimeError):inspect(FIX.replace('physical=1','physical=0'))
    def test_proxy_and_settle_required(self):
        for old,new in [('proxy_registered=1','proxy_registered=0'),('peak_actual_proxy_cm=4','peak_actual_proxy_cm=0'),('actual_original=1','actual_original=0')]:
            with self.assertRaises(RuntimeError):inspect(FIX.replace(old,new))
    def test_prior_contact_cannot_be_reused(self):
        rows=FIX.splitlines();rows[3],rows[4]=rows[4],rows[3]
        with self.assertRaises(RuntimeError):inspect('\n'.join(rows))
    def test_source(self):
        source=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands';life=(source/'WildwoodStudio/StudioGroundLifeNative.h').read_text();ui=(source/'UI/WayfinderStudioCoverageReview.cpp').read_text();scope=(source/'WildwoodStudio/StudioDuffBedsScope.h').read_text();route=(source/'WildwoodStudio/StudioRoute.h').read_text()
        self.assertIn('ObserveDuffFootPlant(Before,Motion->Contacts,Hit.ImpactPoint,Speed)',life)
        self.assertIn('for(int32 I=Before;I<Contact.Active.Num();++I)',life)
        self.assertIn('Actual.Equals(Trace.End,.02)',life)
        self.assertIn('DuffFootScope(Args)',ui);self.assertIn('DryCorridor(Start,Heading,Hold',ui)
        self.assertIn('StudioDuffFootWitness',route);self.assertIn('StudioDuffBedsMaterial',scope)
        block=ui[ui.index('if(DuffFootWitness&&Region'):ui.index('if(FParse::Param(Args,TEXT("StudioCanopyTransect")))',ui.index('if(DuffFootWitness&&Region'))]
        self.assertNotIn('SetActorLocation',block);self.assertNotIn('TeleportTo',block);self.assertNotIn('Contact.Plant',block)
if __name__=='__main__': unittest.main()
