"""Reader controls with synthetic launch and surface records."""
from contextlib import redirect_stdout
from io import StringIO
from math import sqrt
from unittest import TestCase,main
from PlungeWalk import jets,breakup,needles,crest


class TestDrop(TestCase):
    def test_voice(self):
        from SurveyRoar import check
        sample=''.join(
            f'PROVINCE_ROAR seed=232 voice=11 walk={walk} paused=0 tree={tree} playing=1 distance_m={metres} '
            f'depth_cm=175 gain=.15 cover={tree} cutoff={(12500-11000*tree)/(1+.011*metres)}\n'
            for walk,metres,tree in ((0,22,0),(1,20,0),(1,19,0),(1,17,0),(0,48,1),(0,14,0)))+'PROVINCE_ROAR stop=1\n'
        with redirect_stdout(StringIO()):
            check(sample,[232])
            for a,b in (('stop=1','stop=0'),('voice=11','voice=10'),('seed=232','seed=204'),
                        ('depth_cm=175','depth_cm=0'),('gain=.15','gain=0.'),('cover=0','cover=1'),('tree=1','tree=0'),
                        ('walk=1 paused=0','walk=1 paused=1'),('walk=1','walk=0')):
                with self.subTest(a=a),self.assertRaises(AssertionError):
                    check(sample.replace(a,b,1),[232])

    def test_crown(self):
        sample=''
        for seed in (232,204,17437):
            reach=int(seed==17437)
            name=f'id={seed+100} model=abc{seed}'
            sample+=(f'PROVINCE_RIVER_TREE {name} lod=0 moved=18\n'
                     'PROVINCE_FALL reach=0\n'
                     f'PROVINCE_CREST seed={seed} samples=22896\n'
                     f'PROVINCE_NEEDLE seed={seed} {name} reach={reach} fall=0 heads=3 block=0 vertex=26 '
                     'local=4 tip_cm=310,300,451 patch=55 face=2 wet_cm=310,0,51 gap_cm=500 blocked=0\n'
                     f'PROVINCE_PORTRAIT {name} reach={reach}\n')
        with redirect_stdout(StringIO()):
            needles(sample)
            crest(sample)
            for a,b in (('seed=232','seed=204'),('lod=0','lod=3'),('heads=3','heads=0'),
                        ('local=4','local=28'),('wet_cm=310','wet_cm=nan'),('face=2','face=-2'),
                        ('blocked=0','blocked=-1'),('reach=1','reach=0'),('fall=0','fall=1'),
                        ('gap_cm=500','gap_cm=501'),('samples=22896','samples=22895')):
                broken=sample.replace(a,b,1)
                with self.subTest(a=a),self.assertRaises(AssertionError):
                    crest(broken)
                    needles(broken)

    def test_rebound(self):
        sample=''.join(f'PROVINCE_BASIN seed={seed} faces=170\n'
            f'PROVINCE_BREAKUP seed={seed} frames=48 start=2389 keep=29867 wet_cm=0.02540 '
            'depth_cm=226.22 visible=1000 retired=7 travel_cm=85.0 wind=4.,2.\n'
            for seed in (232,204,17437))
        with redirect_stdout(StringIO()):
            breakup(sample)
            for a,b in (('seed=232','seed=204'),('seed=204','seed=232'),('faces=170','faces=0'),
                        ('BASIN','X'),('BREAKUP','Y'),('frames=48','frames=47'),('keep=29867','keep=29866'),
                        ('wet_cm=0.02540','wet_cm=.1'),('visible=1000','visible=0'),
                        ('depth_cm=226.22','depth_cm=0.'),('travel_cm=85.0','travel_cm=nan'),
                        ('wind=4.','wind=inf'),('retired=7','retired=-1')):
                with self.subTest(a=a),self.assertRaises(AssertionError):
                    breakup(sample.replace(a,b,1))

    def test_flight(self):
        visit=''
        for seed,head in [(232,1014.49),(204,933.16),(17437,897.51)]:
            seconds=sqrt(head/490.3325)
            visit+=(f'PROVINCE_JET seed={seed} seconds={seconds:.6f} run_cm=321 head_cm={head} depth_cm=135.2\n'
                    'PROVINCE_FLIGHT updates=48 elapsed=1.958333 motion_cm=3.2 impact_cm=.031\n'
                    'PROVINCE_BRINK upper=35 lower=47\n'
                    f'PROVINCE_FALL paths=56 head_m={head*.01:.4f}\n'
                    'PROVINCE_PLUNGE streams=56 nodes=1425 faces=2688 replaced=167\n')
        with redirect_stdout(StringIO()):
            jets(visit)
            for key,bad in [('seed=204','seed=232'),('seconds=1.','seconds=2.'),('depth_cm=135.2','depth_cm=32'),
                            ('run_cm=321','run_cm=420'),('PLUNGE','SKIP'),('upper=35','upper=0'),
                            ('lower=47','lower=0'),('head_cm=933','head_cm=934'),('paths=56','paths=54'),
                            ('updates=48','updates=47'),('elapsed=1.','elapsed=2.'),('motion_cm=3.2','motion_cm=0'),
                            ('impact_cm','none'),('impact_cm=.031','impact_cm=nan'),
                            ('impact_cm=.031','impact_cm=.100'),('faces=2688','faces=2690'),('nodes=1425','nodes=0'),('replaced=167','replaced=0')]:
                with self.subTest(key=key),self.assertRaises(AssertionError):
                    jets(visit.replace(key,bad,1))


if __name__=='__main__':
    main()
