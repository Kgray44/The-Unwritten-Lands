"""Reader controls with synthetic launch and surface records."""
from contextlib import redirect_stdout
from io import StringIO
from math import sqrt
from unittest import TestCase,main
from PlungeWalk import jets


class TestDrop(TestCase):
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
