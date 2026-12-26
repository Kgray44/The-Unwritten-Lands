from pathlib import Path
import sys,unittest
R=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(R/"Tools/Verdant/Studio"))
from StudioHanamiPetalDepositUndercoatMaterial import apply,TEXTURE_INPUTS,ACTIVE_INPUT
class Deposit(unittest.TestCase):
 def test_graph_insert(self):
  base="float3 base=A;\nfloat3 normal=N;\nfloat rough=R;\nfloat ao=Ao;\nreturn base;\n"
  g=apply(base)
  self.assertIn("if(StudioPetalDepositActive>0.)",g)
  for token in (*TEXTURE_INPUTS,ACTIVE_INPUT,"(metres+float2(256.,256.))/512.","metres/.28","RockB*RockW+(base-RockB*RockW)","PetalDepositB.a"):
   self.assertIn(token,g)
  self.assertEqual(g.count("float ao=Ao;"),1)
  self.assertTrue(g.endswith("return base;\n"))
 def test_actual_mask_contract(self):
  s=(R/"Source/UnwrittenLands/WildwoodStudio/HanamiSpringDepositUndercoat.h").read_text()
  for token in ("nativeAccepted","std::sort(ordered.begin()","cover.Hidden","Bloom::Dry(corner)","MaximumTransfer=.78","!actualAtlasReady||!physicalDry"):
   self.assertIn(token,s)
 def test_original_source_atlas_only(self):
  s=(R/"Tools/Verdant/Studio/PrepareHanamiPetalUndercoatAtlas.py").read_text()
  for token in ("source-5.tsv","source-6.tsv","source-7.tsv","len(shapes)==97","len(part)==112","triangle_ids","MESH_SCALE=.48","actual_alpha_coverage=None"):
   self.assertIn(token,s)
if __name__=="__main__":unittest.main()
