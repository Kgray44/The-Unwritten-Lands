import unittest
from GroundTreatment import derive,ANCHOR,PATCH
class GroundTest(unittest.TestCase):
    code='float stone,gravel,sandMask,strength,vaAmount,vaCover; float2 BankUV; float3 vaFloor,vaBase; '+ANCHOR+' float GroundWetness,vbZone;'
    def test_precise_only_insert(self):
        x=derive(self.code);self.assertEqual(x.replace(PATCH,''),self.code)
        self.assertIn('vaFloor = lerp(vaFloor,vaBase',x);self.assertIn('vaAmount = max',x)
    def test_reject_channel_missing(self):
        with self.assertRaises(ValueError):derive(self.code.replace('BankUV','NotBank'))
    def test_reject_duplicate_anchor(self):
        with self.assertRaises(ValueError):derive(self.code+ANCHOR)
if __name__=='__main__':unittest.main()
