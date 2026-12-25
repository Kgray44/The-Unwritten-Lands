import unittest
from pathlib import Path
from CanopyTransectEvidence import compare,inspect
ROOT=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands'
def fixture(trial):
    s=['STUDIO_CANOPY_TRANSECT_PLAN origin=0,0 direction=1,0 dense=.2 field=.8 intermediate=3 boundaries=2 extent_m=32 planner_not_optical=1',f'STUDIO_CANOPY_TRANSECT_INITIAL diagnostic_relocations=1 trial={int(trial)}']
    for i in range(5):
        s.append(f'STUDIO_CANOPY_TRANSECT_SHOT sample={i} planned_m={8*i} progress_m={8*i} cross_m=0 light=.5 eye=0,0,0 rot=0,0,0 fov=90 walked_m={8*i} grounded=1 actual_input={int(i>0)}')
        s.append(f'STUDIO_CANOPY_TRANSECT_LIGHT sample={i} values=1,2,3,4,5,6,7,8,9,10,11')
        s.append(f'STUDIO_CANOPY_TRANSECT_RESIDENT sample={i} xy={8*i},0 signed_near=9 signed_far=9 actual_registered=1')
        for k in range(9):s.append(f'STUDIO_CANOPY_TRANSECT_TILE sample={i} tile={k},0 far_ids=abc far_pose=def far_items=3')
    s+=['STUDIO_CANOPY_TRANSECT_CROSS index=1','STUDIO_CANOPY_TRANSECT_CROSS index=2','STUDIO_CANOPY_TRANSECT PASS stations=5 diagnostic_relocations=1 continuous_frames=100 walked_m=32 boundaries=2 optical_cover=0 release=0']
    return '\n'.join(s)
class Contract(unittest.TestCase):
 def test_match_and_fail(self):
    a=inspect(fixture(False),False);b=inspect(fixture(True),True);self.assertFalse(compare(a,b)['release_eligible'])
    for old,new in [('far_ids=abc','far_ids=bad'),('eye=0,0,0','eye=90,0,0'),('values=1,2','values=3,2')]:
        with self.assertRaises(ValueError):compare(a,inspect(fixture(True).replace(old,new),True))
    with self.assertRaises(ValueError):inspect(fixture(False).replace('diagnostic_relocations=1','diagnostic_relocations=2'),False)
 def test_native_calls(self):
    s=(ROOT/'UI/WayfinderStudioCoverageReview.cpp').read_text().split('if(FParse::Param(Args,TEXT("StudioCanopyTransect")))',1)[1].split('if(GroundMacro)',1)[0]
    self.assertEqual(s.count('TeleportTo('),1);self.assertIn('GameKey(EKeys::W,true)',s);self.assertIn('DryCorridor(',s);self.assertIn('actual motion discontinuity',s)
    self.assertIn('StudioCanopyTransectWitness',s);self.assertIn('StudioMacroLighting',s);self.assertIn('StudioHighlightContrastTrial',s)
    w=(ROOT/'WildwoodStudio/StudioWorld.cpp').read_text();self.assertIn('Values[14]<.72||Values[15]<.72||Values[16]<.72',w);self.assertIn('actual_registered=1',w)
if __name__=='__main__':unittest.main()
