import unittest
from GroundTreatment import *
class GroundTest(unittest.TestCase):
    code=('float stone,gravel,sandMask,strength,vaAmount,vaCover,inland,turf,vkEarth,vcMask,veApron,footprint,base,rough,slope,SurfaceAO; float2 BankUV,vaUV,vaAxis,vaCross,vaDx,vaDy; float3 vaFloor,vaBase; '+
          CACHE_ANCHOR+' '+CACHE_SAMPLE+' '+ANCHOR+' '+RESERVOIR+' float GroundWetness,vbZone,SoilPrintCount;')
    def test_precise_only_insert(self):
        x=derive(self.code)
        self.assertEqual(x.replace(CACHE_DECL,'').replace(CACHE_READ,'').replace(MICRO_PATCH,''),self.code)
        self.assertIn('VaORHMap.SampleGrad(VaORHMapSampler,lhUV,vaDx,vaDy).b',x)
        self.assertIn('lhI<6',x);self.assertIn('clamp(LanternReliefCm,0.,3.)',x)
        self.assertLess(x.index('base=lerp(base,lhBase,lhDry);'),x.index(RESERVOIR))
        self.assertIn('SoilPrintCount',x)
    def test_v1_exact_upgrade_witness(self):
        x=derive_v1(self.code);self.assertEqual(x.replace(PATCH,''),self.code)
        self.assertIn('vaAmount = max',x)
        with self.assertRaises(ValueError):derive(x)
    def test_reject_channel_missing(self):
        for name in ('BankUV','veApron','SoilPrintCount','SurfaceAO'):
            with self.assertRaises(ValueError):derive(self.code.replace(name,'NotChannel'))
    def test_reject_duplicate_anchor(self):
        for anchor in (CACHE_ANCHOR,CACHE_SAMPLE,RESERVOIR):
            with self.assertRaises(ValueError):derive(self.code+anchor)
if __name__=='__main__':unittest.main()
