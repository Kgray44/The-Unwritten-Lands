"""Reader controls only. Never use generated rows as a terrain reference."""
import unittest
from PluckWalk import reference, verify, compare, SEEDS


class PluckTest(unittest.TestCase):
    def setUp(self):
        self.grid = self.live = ''
        self.logs = {}
        for s in SEEDS:
            self.grid+=f'PLC1 grid seed={s} ground={s:016x}\n'
            for n in range(2):
                self.grid+=f'site={n} spruce=20 maple=3 birch=4 vertices=360 stamp={s+n:x}\n'
            rows=''
            for r in range(3):
                rows+=f'PLC1 seed={s} r={r} nodes=33 cut=398 kept=120 deposits=2\n'
                self.live+=f'PROVINCE_PLUCK seed={s} ground={s:016x} reach={r} cuts=33 removed_l=398 retained_l=120 deposits=2\n'
            self.live+=f'PROVINCE_GRID seed={s} blocks=10\n'
            self.logs[s]=rows+f'PLC1 changed=62 steep=4->7 terrain={s:016x}\nPLC1 replay seed={s} passed\n'
        self.grid+='PLC1 grid passed\n'

    def test_replay(self):
        expected, ledgers = reference(self.grid,self.logs)
        self.assertEqual(expected[232][1][0],'00000000000000e8')
        verify(self.live,expected,ledgers)
        for a,b in [('reach=1','reach=2'),('cuts=33','cuts=31'),('removed_l=398','removed_l=389'),
                    ('deposits=2','deposits=1'),('retained_l=120','retained_l=102'),
                    ('PLUCK','CUT'),('000000e8','000000e9'),('seed=204','seed=232')]:
            self.assertRaises(AssertionError,verify,self.live.replace(a,b,1),expected,ledgers)

    def test_closed(self):
        for word in ['site=0','PLC1 grid passed','000000e8']:
            self.assertRaises(AssertionError,reference,self.grid.replace(word,'',1),self.logs)
        for word in ['PLC1 replay','4->7','r=2','000000e8','kept=120']:
            self.assertRaises(AssertionError,reference,self.grid,{**self.logs,232:self.logs[232].replace(word,'',1)})

    def test_route(self):
        a=self.live+'GENESIS_PHOTO position=x\n'*12
        for name in ('SITE','FOAM','BODY','WALK','FALL'):
            a+=f'PROVINCE_{name} actor=34 floor=65 x=31\n'
        b=a.replace('actor=34','actor=183')
        compare(a,b)
        for word in ['position=x','x=31','FOAM','BODY','WALK','FALL']:
            self.assertRaises(AssertionError,compare,a,b.replace(word,'',1))


if __name__=='__main__':
    unittest.main()
