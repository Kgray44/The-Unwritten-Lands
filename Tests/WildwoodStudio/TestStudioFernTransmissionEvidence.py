import unittest,sys
from pathlib import Path
r=Path(__file__).resolve().parents[2];sys.path.insert(0,str(r/'Tools/Verdant/Studio'))
from StudioFernTransmissionEvidence import inspect_tiles,compare_tiles,mat
class TileEvidence(unittest.TestCase):
 def row(self,arm='FernReference',tile='1,-2',fern=4,grass=11,ids='0000000000000001',pose='00000002'):
  return f'STUDIO_FERN_TRANSMISSION_TILE tile={tile} arm={arm} fern={fern} grass={grass} ids={ids} pose={pose} fern_material={mat(arm)} grass_material={mat(arm,True)} actual_registered=1 rooted_wpo=1\n'
 def test_true_common_and_retirement(self):
  a=inspect_tiles(self.row()*2,'FernReference');b=inspect_tiles(self.row('FernPositive'),'FernPositive');x=compare_tiles(a,b)
  self.assertEqual(a['visits'],2);self.assertEqual(x['common_fern'],4);self.assertFalse(x['whole_world_render_qualification']);self.assertEqual(mat('FernPositive',True),mat('FernReference',True))
 def test_changed_identity_or_wrong_grass_reject(self):
  a=inspect_tiles(self.row(),'FernReference');b=inspect_tiles(self.row('FernPositive',ids='0000000000000002'),'FernPositive')
  with self.assertRaises(AssertionError):compare_tiles(a,b)
  with self.assertRaises(AssertionError):inspect_tiles(self.row()+self.row(fern=5),'FernReference')
  with self.assertRaises(AssertionError):inspect_tiles(self.row('FernPositive').replace(mat('FernPositive',True),mat('FernPositive')),'FernPositive')
  with self.assertRaises(AssertionError):inspect_tiles(self.row()+'STUDIO_FERN_TRANSMISSION_TILE_FAIL tile=1,-2','FernReference')
if __name__=='__main__':unittest.main()
