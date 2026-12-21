"""Synthetic traversal receipts. These tests do not exercise the engine."""
import unittest
import CanopyCrossing as x


def example(arm,back,third):
    survey,first,east,north,moves,stations=x.SLICES[arm-1]
    name='ABCD'[arm-1]+('Reverse' if back else '')
    inputs=[] if third else [(1002,'Input.+key V'),(1003,'Input.-key V')]
    commands=x.c.w.EDGES[:12]+inputs+[(1090,'Genesis.BookRoute V15Canopy'+name)]
    lines=[f'CsvExecCommand : {k}" [Frame {i}]' for i,k in commands]
    steps=len(moves)
    grid=[(east,north)]
    for m in moves:
        dx,dy={'N':(0,4),'S':(0,-4),'W':(-4,0),'E':(4,0)}[m]
        east+=dx
        north+=dy
        grid.append((east,north))
    base=f'digest=845b1ddb survey={survey} reverse={int(back)}'
    probes=steps*16+1
    lines.extend([f'LL_CROSS arm={arm} digest=845b1ddb first={first} last={first+steps} reverse={int(back)} treatment=0',
                  f'V15_READY probes={probes} radius=42 half=96'])
    targets=range(steps-1,-1,-1) if back else range(1,steps+1)
    for k in targets:
        lines.append(f'V15_EDGE to={k} t=1 x=0 y=0 feet=0')
    n=0
    for stop in (range(4,-1,-1) if back else range(5)):
        v=stations[stop]
        a,b=grid[v]
        lines.append(f'V15_STOP {base} stop={stop} vertex={v} x={a} y={b} feet=50')
        for j in range(1 if third else 5):
            f=1400+n*60
            gt=f'[stamp][{f%1000:3}]LogTemp: Display: '
            rt=f'[stamp][{(f+1)%1000:3}]LogTemp: Display: '
            view='V15_VIEW' if j==0 else 'DEEP_VIEW view='+str(j)
            lines.extend([gt+f'MOTION_HOST f={f} first={int(not third)}',
                          gt+f'MOTION_CLOTH f={f} wx=600 wy=200 gust=1 wet=0',
                          gt+f'{view} stop={stop} xyz_cm=0,0,12 direction=0,90 fov=90.000',
                          gt+f'Tracing Screenshot "ScreenShot{n:05}" taken with size: 1600 x 900',
                          rt+f'RAD_VIEW f={f} key=1 primary=0,0,1600,900 secondary=1600,900 output=0,0,1600,900 '
                          'target=1600,900 cut=0 aa=4 fov=90 blur=0 jitter=0,0 evBias=.5 historyPct=200',
                          rt+f'RAD_BUFFER f={f} size=1600,900 format=18',
                          rt+f'RAD_CRYSTAL f={f} key=1 eye=0,0,12 aim=0,90,0 sim={f/24} dt=0.0416667'])
            n+=1
    lines.append(f'V15_END {base} result=complete probe={probes} target={targets[-1]} visits=5 t=55')
    return '\n'.join(lines)


class Crossings(unittest.TestCase):
    def test_all_orders(self):
        for arm in range(1,5):
            for reverse in (False,True):
                for third in (False,True):
                    text=example(arm,reverse,third)
                    route=x.route(text,False)
                    shots=x.witnesses(text,route)
                    self.assertEqual(len(shots),5 if third else 25)
                    self.assertTrue(all(s['submitted'] for s in shots))

    def test_wrong_route(self):
        text=example(3,True,False)
        for a,b in [('first=19','first=11'),('V15_READY probes=129','V15_READY probes=128'),
                    ('result=complete','result=drift'),('V15_EDGE to=7','V15_EDGE to=3'),
                    ('vertex=8','vertex=7'),('survey=0','survey=1'),('feet=50','feet=nan')]:
            self.assertIn(a,text)
            with self.subTest(marker=a),self.assertRaises(ValueError):
                x.route(text.replace(a,b),False)

    def test_camera_lag(self):
        text=example(1,False,False)
        text=('[stamp][  0]LogTemp: Display: RAD_VIEW f=0 key=1\n'*2)+text
        walk=x.route(text,False)
        data=x.witnesses(text.replace('RAD_CRYSTAL f=1520','UNAVAILABLE f=1520'),walk)
        self.assertIsNone(data[2]['submitted'])
        self.assertEqual(data[10]['frame'],2000)
        alternate=text.replace('RAD_CRYSTAL f=1520',
            'RAD_CANOPY_STATE f=1520 visible=1 groups=22 rows=8922\n[stamp][521]LogTemp: Display: '
            'RAD_CANOPY f=1520 jitter=0,0 rect=0,0,1600,900 candidate=0')
        self.assertEqual(x.witnesses(alternate,walk)[2]['source'],'RAD_CANOPY')
        with self.assertRaises(ValueError):
            x.witnesses(alternate.replace('visible=1','visible=0'),walk)
        for a,b in [('MOTION_HOST f=2000','MOTION_HOST f=2001'),('first=1','first=0'),
                    ('ScreenShot00011','ScreenShot00012'),('dt=0.0416667','dt=0.0166667'),('eye=0,0,12','eye=0,0,13'),
                    ('primary=0,0,1600,900','primary=0,0,1336,751'),('DEEP_VIEW view=1','DEEP_VIEW view=2')]:
            self.assertIn(a,text)
            with self.subTest(marker=a),self.assertRaises(ValueError):
                x.witnesses(text.replace(a,b),walk)


if __name__=='__main__':
    unittest.main()
