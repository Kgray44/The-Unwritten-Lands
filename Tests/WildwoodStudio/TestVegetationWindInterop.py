import sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/"Tools/Verdant/Studio"))
from VegetationWindInterop import *
class WindInterop(unittest.TestCase):
 def row(self,n="actual-one",bones=1958,poses=8,minimum=0):
  return DynamicAsset(n,bones,poses,bones,True,True,True,True,True,minimum)
 def test_cardinal_actual_roster_budget(self):
  r=dynamic_roster([self.row(),self.row("another",900)])
  self.assertEqual(r["transforms"],2*8*(1958+900));self.assertFalse(r["actual_motion"]);self.assertFalse(r["local_per_instance_force_qualified"])
 def test_no_force_pool_silent_admission(self):
  with self.assertRaisesRegex(ValueError,"nonzero active pool"):dynamic_roster([self.row(poses=9,minimum=1)])
  with self.assertRaisesRegex(ValueError,"distinct"):dynamic_roster([self.row(),self.row()])
  with self.assertRaisesRegex(ValueError,"reserve"):dynamic_roster([self.row(str(i),65535)for i in range(3)])
 def hierarchy(self):
  return [PivotElement(0,0,(0,0,0),(0,0,1),"wood"),PivotElement(1,0,(0,0,200),(1,0,0),"wood"),PivotElement(2,0,(10,0,300),(0,1,0),"wood"),PivotElement(3,1,(50,0,300),(1,0,0),"petal"),PivotElement(4,2,(0,50,400),(0,1,0),"petal")]
 def test_pp_verified_topology_not_motion(self):
  r=pp_hierarchy(self.hierarchy(),[0,1,2,3,4],True,True,3)
  self.assertEqual(r["direct_wood_branch_count"],2);self.assertEqual(r["max_depth"],3);self.assertFalse(r["actual_motion"])
 def test_pp_reject_only_leaves_or_unverified_decoder(self):
  with self.assertRaisesRegex(ValueError,"decode"):pp_hierarchy(self.hierarchy(),[0,1,2,3,4],False,True,3)
  with self.assertRaisesRegex(ValueError,"branch source"):pp_hierarchy(self.hierarchy(),[0,3,4],True,True,3)
  with self.assertRaisesRegex(ValueError,"hierarchy"):pp_hierarchy(self.hierarchy(),[0,1,2,3,4],True,True,2)
 def test_pp_reject_cycle(self):
  q=self.hierarchy();q[1]=PivotElement(1,3,(0,0,200),(1,0,0),"wood")
  with self.assertRaisesRegex(ValueError,"cyclic"):pp_hierarchy(q,[0,1,2,3,4],True,True,3)
 def test_wind_only_material_changes(self):
  a=dict(base="opaque",parent_graph="exact",textures={"CA":"true"},static_switches={"wind":True},vectors={},scalars={"Speed":1.,"Color":.4})
  b={**a,"scalars":{"Speed":2.,"Color":.4}}
  self.assertTrue(match_motion_material(a,b,{("scalars","Speed")}))
  b["scalars"]["Color"]=1.
  with self.assertRaisesRegex(ValueError,"non-wind"):match_motion_material(a,b,{("scalars","Speed")})
 def test_actual_shared_owner_units_and_clock(self):
  self.assertTrue(wind_readback((3,0,0),(3,.01,0),1,1.04,"m/s",True))
  with self.assertRaisesRegex(ValueError,"units"):wind_readback((3,0,0),(3,0,0),1,1,"turns",False)
  with self.assertRaisesRegex(ValueError,"vector"):wind_readback((3,0,0),(-3,0,0),1,1,"m/s",True)
if __name__=="__main__":unittest.main()
