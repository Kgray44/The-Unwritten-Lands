"""Parser fixtures only; a real native game route must supply actual logs."""
import unittest
from StudioLifeEvidence import inspect,CODES
PALETTE='\n'.join(f'STUDIO_LIFE_SOURCE code={k} path=/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_{v}.SM_Litter_{v} material=/Game/M exact=1' for k,v in CODES.items())
BEGIN='STUDIO_LIFE_BEGIN exact_sources=5 dust_owner=1'
END='STUDIO_LIFE_END active=0 resting=0 tiles=0 dust_owner=0'
ROOT='GROUND_WITNESS_ROOT_RECOVER index=0 heel_error_cm=0.001 peak_bend_rad=0.2 end_bend_rad=0.0'
RESTORE='STUDIO_LIFE_RESTORE index=0 settled=1 actual=1 rooted=1'
DISPLACE='STUDIO_LIFE_SETTLE index=1 rooted=0 broken=0 actual_delta_or_gap_cm=3.2'
GAP='STUDIO_LIFE_SETTLE index=2 rooted=0 broken=1 actual_delta_or_gap_cm=4.4'
SOLE='\n'.join(f'STUDIO_LIFE_SOLE serial={i+1} side={i%2} physical=1 speed=430 landing=0 wet=0.08 rain=0.0 groups=20 moved=1 snaps={int(i==3)} snap_sound=0 dust=1 active=2' for i in range(4))
SNAP='GROUND_WITNESS_MOVE index=2 code=408 mesh=/Game/UnwrittenLands/Verdant/Arbor/SM_Litter_StormStick.SM_Litter_StormStick speed=430.0 landing=0.0 wet=0.08 rain=0.0 distance=4.1 lift=1.2 broken=1 pieces=2 active=2 resting=0 rooted=0'
GOOD='\n'.join((PALETTE,BEGIN,'STUDIO_LIFE_TILE tile=0,0 count=89 planned=92',SOLE,ROOT,RESTORE,DISPLACE,GAP,SNAP,END))
class Evidence(unittest.TestCase):
    def test_actual_scope(self):
        v=inspect(GOOD);self.assertEqual(v['actual_sole_events'],4);self.assertTrue(v['all_categories_qualified'])
    def test_reject_unconfirmed_response_and_restoration(self):
        for s in (GOOD.replace('physical=1','physical=0'),GOOD.replace('actual=1 rooted','actual=0 rooted'),GOOD.replace('count=89','count=97'),GOOD.replace('heel_error_cm=0.001','heel_error_cm=0.5'),GOOD.replace(GAP,''),GOOD.replace(DISPLACE,''),GOOD.replace(SNAP,''),GOOD.replace('SM_Litter_StormStick.SM_Litter_StormStick speed=','SM_Fake.SM_Fake speed='),GOOD.replace(END,'')):
            with self.assertRaises(ValueError):inspect(s)
if __name__=='__main__':unittest.main()
