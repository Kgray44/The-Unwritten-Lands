import hashlib, math, os, re, sys, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Verdant/Studio'))
from StudioSteepSlopeV2Material import HLSL,projection_weights,ROCK_METRES,TILE_METRES
from StudioSteepSlopeMaterial import projection_weights as OLD
from StudioGroundMaterial import HLSL as V1
class Candidate(unittest.TestCase):
    def test_projection(self):
        for g in (0,.0775,.1319,.5913,1,2,10,100):
            for a in range(0,360,5):
                n=(g*math.cos(math.radians(a)),g*math.sin(math.radians(a)),1)
                w=projection_weights(*n)
                self.assertAlmostEqual(sum(w),1)
                self.assertTrue(all(0<=x<=1 for x in w))
        self.assertEqual(projection_weights(0,0,1),(0,0,1))
        self.assertGreater(sum(projection_weights(.5913,0,1)[:2]),.37)
        self.assertLess(sum(OLD(.5913,0,1)[:2]),.15)
        self.assertGreater(projection_weights(10,0,1)[0],.90)
    def test_exact_source_graph(self):
        source=os.environ.get('STUDIO_STEEP_SLOPE_ORIGINAL')
        if not source:self.skipTest('actual private V1 binary unavailable')
        b=Path(source).read_bytes()
        self.assertEqual(hashlib.sha256(b).hexdigest(),'40455effb010e78e06333a930ef17688b9bd613b076da3e22de72f766f469930')
        i=b.index(b'// Studio custom procedural mesh: source PBR')
        self.assertEqual(b[i:b.index(b"\x00",i)].decode(),V1)
    def test_shader(self):
        self.assertEqual(HLSL.count('SampleGrad('),27)
        self.assertIn('cross(ddx(Pm),ddy(Pm))',HLSL)
        self.assertIn('float3 axisA=abs(fn)',HLSL)
        self.assertIn('ddx(Pm.yz)*float2(sx,1.)',HLSL)
        self.assertNotIn('slopeMix',HLSL)
        self.assertNotIn('PixelDepthOffset',HLSL)
        self.assertEqual(ROCK_METRES,3.25)
        self.assertEqual(TILE_METRES["Rock"],3.25)
        for x in ('float SoilW=','float wetDiffuse=','SurfaceNormal=','float meanHeight='):
            self.assertEqual(next(l for l in V1.splitlines() if l.startswith(x)),next(l for l in HLSL.splitlines() if l.startswith(x)))
    def test_source_trial_isolation(self):
        d=ROOT/'Source/UnwrittenLands/WildwoodStudio'
        n=(d/'StudioGroundNative.cpp').read_text();w=(d/'StudioWorld.cpp').read_text();r=(d/'StudioRoute.h').read_text()
        self.assertIn('bRockShelf&&(bSteep||bSteepV2||bSteepV3)',n)
        self.assertIn('if(int(bSteep)+int(bSteepV2)+int(bSteepV3)>1)',n)
        self.assertIn('WayfinderTest-Studio-Coverage-SteepSlope-',n)
        self.assertIn('StudioSlopeFaceWitness',r)
        self.assertIn('Surface->GetProcMeshSection(0)',w)
        self.assertIn('if(RockShelfTrial)Spec.Version=WildwoodStudio::RockShelfTerrainVersion',w)
        self.assertIn('actual_cpu_mesh=1 gpu_uv_readback=0',(d/'StudioSlopeFaceWitness.h').read_text())
    def test_physical_trial_source(self):
        d=ROOT/'Source/UnwrittenLands/WildwoodStudio'
        s=(d/'StudioTerrain.h').read_text();f=(d/'StudioRockShelfRelief.h').read_text();a=(d/'StudioAdaptiveField.h').read_text()
        self.assertIn('Version=TerrainVersion',s)
        self.assertIn('if(R.Version!=RockShelfTerrainVersion)return 0.',s)
        self.assertIn('q.Channel||q.Pond||q.Wet||q.MeshWaterChannel||q.MeshWaterSpill||q.MeshWaterConstrained',s)
        self.assertIn('return StudioRockShelfRelief(grade,clearance,q.DrainageDistanceM',s)
        self.assertIn('out.Height+=out.Micro',s)
        self.assertIn('StudioShelfSmooth(2.,4.5,clearance)*StudioShelfSmooth(8.,16.,drain)',f)
        self.assertIn('return .24*exposure*dry*coherent',f)
        self.assertIn('Field.GetRecipe().Version==RockShelfTerrainVersion&&!New.ApplyDryRockRelief',a)
        self.assertNotIn('ShelfBoost',a)
        m=(d/'StudioAdaptiveMesh.h').read_text()
        self.assertIn('Unsafe=Unsafe||A.Channel',m)
        self.assertIn('if(Unsafe)for(unsigned J=0;J<3;++J)Protected[I[K+J]]=1',m)
        self.assertIn('V[K].HeightM=Raised[K]',m)
if __name__=='__main__':unittest.main()
