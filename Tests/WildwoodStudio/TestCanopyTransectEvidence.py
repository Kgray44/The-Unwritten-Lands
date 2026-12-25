import unittest
from pathlib import Path
from CanopyTransectEvidence import compare,inspect
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
def fixture(trial):
    s=['STUDIO_CANOPY_TRANSECT_CANDIDATES count=3 planner_not_optical=1','STUDIO_CANOPY_TRANSECT_PREFLIGHT candidate=0 origin=-1,0 direction=1,0 extent_m=32','STUDIO_CANOPY_TRANSECT_REJECT candidate=0 relocated=1 reason=capsule_sweep sample=3/132','STUDIO_CANOPY_TRANSECT_PREFLIGHT candidate=1 origin=0,0 direction=1,0 extent_m=32','STUDIO_CANOPY_TRANSECT_PLAN origin=0,0 direction=1,0 dense=.2 field=.8 intermediate=3 boundaries=2 extent_m=32 planner_not_optical=1',f'STUDIO_CANOPY_TRANSECT_INITIAL diagnostic_relocations=2 trial={int(trial)} candidate=1 preflight_attempts=2 actual_capsule_samples=132 required_cm=3300 committed_start=1 post_commit_relocations=0']
    for i in range(5):
        s.append(f'STUDIO_CANOPY_TRANSECT_SHOT sample={i} planned_m={8*i} progress_m={8*i} cross_m=0 light=.5 eye=0,0,0 rot=0,0,0 fov=90 walked_m={8*i} grounded=1 actual_input={int(i>0)}')
        s.append(f'STUDIO_CANOPY_TRANSECT_LIGHT sample={i} values=1,2,3,4,5,6,7,8,9,10,11')
        s.append(f'STUDIO_CANOPY_TRANSECT_RESIDENT sample={i} xy={8*i},0 signed_near=9 signed_far=9 actual_registered=1')
        for k in range(9):s.append(f'STUDIO_CANOPY_TRANSECT_TILE sample={i} tile={k},0 far_ids=abc far_pose=def far_items=3')
        s.append(f'STUDIO_CANOPY_TRANSECT_CAPTURE_HOLD sample={i} owner_events={10+20*i} drift_m=.02 fresh_stable_frames=3 suppressed=1 actual_owner=1')
    s+=['STUDIO_CANOPY_TRANSECT_CROSS index=1','STUDIO_CANOPY_TRANSECT_CROSS index=2','STUDIO_CANOPY_TRANSECT PASS stations=5 diagnostic_relocations=2 candidate=1 post_commit_relocations=0 continuous_frames=100 movement_owner_events=100 max_owner_sim_seconds=.54 max_owner_move_m=2.1 walked_m=32 boundaries=2 optical_cover=0 release=0']
    return '\n'.join(s)
class Contract(unittest.TestCase):
 def test_match_and_fail(self):
    a=inspect(fixture(False),False);b=inspect(fixture(True),True);self.assertFalse(compare(a,b)['release_eligible'])
    for old,new in [('far_ids=abc','far_ids=bad'),('eye=0,0,0','eye=90,0,0'),('values=1,2','values=3,2')]:
        with self.assertRaises(ValueError):compare(a,inspect(fixture(True).replace(old,new),True))
    with self.assertRaises(ValueError):inspect(fixture(False).replace('diagnostic_relocations=2','diagnostic_relocations=3'),False)
    with self.assertRaises(ValueError):inspect(fixture(False).replace('post_commit_relocations=0','post_commit_relocations=1'),False)
    with self.assertRaises(ValueError):inspect(fixture(False)+'\nSTUDIO_CANOPY_TRANSECT_PREFLIGHT candidate=2 origin=0,0 direction=1,0 extent_m=32',False)
    with self.assertRaises(ValueError):inspect(fixture(False).replace('actual_capsule_samples=132','actual_capsule_samples=2'),False)
    with self.assertRaises(ValueError):inspect('STUDIO_CANOPY_TRANSECT_CROSS index=1\n'+fixture(False),False)
    with self.assertRaises(ValueError):inspect(fixture(False).replace('candidate=0 relocated=1','candidate=0 relocated=0'),False)
    with self.assertRaises(ValueError):inspect(fixture(False).replace('drift_m=.02','drift_m=.30'),False)
    with self.assertRaises(ValueError):inspect(fixture(False).replace('fresh_stable_frames=3','fresh_stable_frames=1'),False)
 def test_native_calls(self):
    s=(ROOT/'UI/WayfinderStudioCoverageReview.cpp').read_text().split('if(FParse::Param(Args,TEXT("StudioCanopyTransect")))',1)[1].split('if(GroundMacro)',1)[0]
    self.assertEqual(s.count('TeleportTo('),1);self.assertIn('TransectStage>=2||InputHeld',s);self.assertIn('StudioCanopyTransectPlans',s);self.assertIn('actual_capsule_samples',s);self.assertIn('GameKey(EKeys::W,true)',s);self.assertIn('DryCorridor(',s);self.assertIn('actual motion-owner discontinuity',s);self.assertIn('MotionOwner->ReadCurrent',s);self.assertIn('SuppressInput(true)',s);self.assertIn('MotionOwner->LockCapture()',s)
    self.assertIn('StudioCanopyTransectWitness',s);self.assertIn('StudioMacroLighting',s);self.assertIn('StudioHighlightContrastTrial',s)
    w=(ROOT/'WildwoodStudio/StudioWorld.cpp').read_text();self.assertIn('Values[14]<.72||Values[15]<.72||Values[16]<.72',w);self.assertIn('actual_registered=1',w)
if __name__=='__main__':unittest.main()
