import hashlib, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class CoverageDispatch(unittest.TestCase):
 def test_exact_synchronous_dispatch_boundaries(self):
  s=(ROOT/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
  self.assertIn('FORCENOINLINE bool StudioCoverageDispatch(const StageBody& Step)',s)
  self.assertIn('return Step();',s)
  expected={'PveGap': {'lines': 11, 'sha256': 'd0dbf3520424f7d3640ed4a5f6b6884f62fbd410f33550e5cc0ae8451b958cb1'}, 'ShrubOptics': {'lines': 190, 'sha256': '4bbf2ef5687685652c063430d08a26c5654dbfaa6a70db09f826a6d244d35603'}, 'BermudaOptics': {'lines': 141, 'sha256': '6c26e3861e4bd201881933c2cad17f07c5aedc1c64a7ea7f9b943047fd272ca1'}, 'The8Floor': {'lines': 114, 'sha256': 'b8b2d3dce9d017f1ec12e983f401c8d936eb3ab683f829c1d311c3f8cf0284cf'}, 'WaterClearFilm': {'lines': 52, 'sha256': '2e741492aa149779f965fec1bb0966d44d5a1cd2cff7726d6c698d176e049528'}, 'MappedWave': {'lines': 149, 'sha256': 'bf63bb1a0561cc5aeccaadea1205940f66bc8368a4260fb7b684dac85189b89c'}, 'CanopyTransect': {'lines': 85, 'sha256': '4fecbad4be2ef676fe4cc2210e51bf68006fc7a88c2751d557debe9fb3621f2b'}, 'GroundMacro': {'lines': 470, 'sha256': '040dc30e3f2c271c3e5c55b0343cd69a2f834ee477aee3ff2911efb43de8cce4'}, 'Hydraulic': {'lines': 204, 'sha256': '785a4213bf58b0f20ee5fcd8a15ef9a18ba7431dfa17e29ae8b02f4dbc1d0767'}, 'General': {'lines': 598, 'sha256': '3d2e2f47150f9eee982d11d83f1aafb5d7cdd67d44dd7cb1a96a144b2160093f'}}
  for name,info in expected.items():
   token='return StudioCoverageDispatch([&]() -> bool { // '+name
   start=s.index(token)+len(token)
   if name=='General':start+=1
   finish=s.index('\n    });' if name=='General' else '\n        });',start)
   body=s[start:finish]
   self.assertEqual(hashlib.sha256(body.encode()).hexdigest(),info['sha256'],name)
  self.assertEqual(s.count('return StudioCoverageDispatch([&]() -> bool { // '),len(expected))
if __name__=='__main__':unittest.main()
