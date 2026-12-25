import sys,unittest
from pathlib import Path
R=Path(__file__).resolve().parents[2]
sys.path[:0]=[str(R/'Tools/Verdant/Studio'),str(R/'Tools/Verdant/Lantern')]
from StudioRootedWindEvidence import coverage,macro
from LivingGroundWind import offset
class RootedScanWind(unittest.TestCase):
 def test_actual_rooted_admission(self):
  native=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArtNative.cpp').read_text()
  roles=(R/'Source/UnwrittenLands/WildwoodStudio/ForestArt.h').read_text()
  self.assertIn('const bool Alive=Rooted(Group.Kind)',native)
  self.assertIn('k==Role::Fern||k==Role::Grass||k==Role::Flower||CC0Living(k)',roles)
  self.assertEqual(native.count('if(CC0Living(Group.Kind)||GroundAccentLiving(Group.Kind)){'),0)
  self.assertIn('if(Alive){\n                // All native rooted materials',native)
  self.assertIn('if(Alive){\n                const auto& D=Batch->GetCustomPrimitiveData().Data;',native)
  self.assertIn('D[21]==float(Bounds.GetSize().Z)',native)
  self.assertIn('else if(CC0Living(Group.Kind))',native)
  self.assertIn('STUDIO_SCAN_ROOTED_BATCH tile=',native)
  world=(R/'Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp').read_text()
  self.assertIn('WindCPD[21]!=float(WindBounds.GetSize().Z)',world)
  self.assertIn('WindHeel.Equals(Item->SourceHeel,.001)',world)
  self.assertIn('Pose.TransformPosition(WindHeel).Equals(Actual.ActualHeelWorld,.01)',world)
  self.assertIn('FVector2D::Distance(WindOwner,FVector2D(WindActual.R,WindActual.G))>.03',world)
 def test_exact_existing_wind_zero_height_vs_actual_fern(self):
  # Actual native fern_02_a source height 28.680 cm (5de8); no gain changes.
  self.assertEqual(offset(28.68,0,0,6,2,1,2),(0,0,0))
  self.assertEqual(offset(0,0,28.68,6,2,1,2),(0,0,0))
  self.assertEqual(offset(28.68,0,28.68,0,0,1,2),(0,0,0))
  a=offset(28.68,0,28.68,6,2,1,2,local=(20,0));b=offset(28.68,0,28.68,6,2,2,2,local=(0,20))
  self.assertNotEqual(a,b);self.assertGreater(a[0],1.);self.assertLess(abs(a[2]),9.36)
 def test_reconcile_receipts_fail_closed(self):
  data='\n'.join(f'STUDIO_GROUND_SOURCE role={k} variant=0 height_m=.2868\nSTUDIO_SCAN_ROOTED_BATCH tile=0,0 role={k} variant=0 count=3 heel_z=0 height=28.68 heel_x=0 heel_y=0 wpo=1 registered=1\nSTUDIO_ART_BATCH tile=0,0 role={k} variant=0 count=3' for k in (4,5,6))
  self.assertEqual(coverage(data)['actual_role_instance_registrations'],{4:3,5:3,6:3})
  with self.assertRaises(ValueError):coverage(data.replace('height=28.68','height=0.0',1))
  with self.assertRaises(ValueError):coverage(data.replace('STUDIO_SCAN_ROOTED_BATCH','OMITTED',1))
  root='STUDIO_GROUND_ROOT_WIND scene=ForestFern id=1 role=4 index=13 frame=3 root_z=0 height=28.68 root_x=0 root_y=0 pose_scale=1,1,1 owner_mps=6,2 mpc_mps=6,2 cpd_match=1 registered=1 heel_match=1 optical_motion=0\nSTUDIO_GROUND_MACRO_SHOT target=ForestFern id=1 role=4 frame=3 wind_mps=6,2'
  root+='\nSTUDIO_FERN_TRANSMISSION_MOTION_COMPLETE target=ForestFern id=1 request_frame=3 complete_frame=4\nSTUDIO_GROUND_ROOT_MPC_COMPLETE target=ForestFern id=1 request_frame=3 complete_frame=4 mpc_mps=6,2 owner_mps=6,2'
  self.assertFalse(macro(root,expected_count=1)['optical_motion_qualified'])
  with self.assertRaises(ValueError):macro(root.replace('STUDIO_GROUND_ROOT_MPC_COMPLETE','OMITTED'),expected_count=1)
  with self.assertRaises(ValueError):macro(root.replace('mpc_mps=6,2','mpc_mps=0,0'),expected_count=1)
if __name__=='__main__':unittest.main()