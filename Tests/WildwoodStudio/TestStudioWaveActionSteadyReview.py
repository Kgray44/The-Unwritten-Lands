from pathlib import Path
import sys,unittest
W=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(W/'Tools'))
from StudioWaveActionSteadyReview import compare
class Test(unittest.TestCase):
    def test_no_fake_sample(self):
        p=(W/'Source/UnwrittenLands/WildwoodStudio/StudioSurfaceWindTextureNative.h').read_text()
        self.assertIn('StationSeriesNext=Now+SamplePeriod',p);self.assertIn('?.06:.1',p)
        p=(W/'Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp').read_text()
        self.assertIn('if(WaveCPUStudy&&Clock<60.)return true;',p);self.assertIn('if(WaveCPUStudy)return true;',p)
        p=(W/'Source/UnwrittenLands/WildwoodStudio/StudioControlledGustFrontNative.h').read_text()
        self.assertIn('SteadyControlRequested()&&CPUStudyScope(World,Authority)',p);self.assertIn('StudioWaterWeather=',p)
    def test_nearest_actual_only(self):
        def fixture(steady,epoch):
            return dict(steady=steady,epoch=epoch,camera={'eye':'1'},proof={'corridor':1},cpu={'fixed_identity':('1','2','3','12,0','2','94'),'first':{'initial_j':'45'},'stations':{i:[(str(i),epoch+j*.25,.01 if steady else .02,0,0) for j in range(-10,100)] for i in range(3)}})
        a,b=fixture(True,60.9),fixture(False,61.1);q=compare(a,b)
        self.assertGreater(len(q['stations'][0]),70);self.assertFalse(q['visual_advance_cue_qualified'])
        b['epoch']=62.0
        with self.assertRaises(ValueError):compare(a,b)
if __name__=='__main__':unittest.main()
