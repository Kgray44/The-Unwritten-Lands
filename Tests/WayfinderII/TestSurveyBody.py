"""Synthetic controls for the character walk reader, never gameplay evidence."""
import unittest
from SurveyBody import inspect
from SurveyWalk import route


def control():
    rows=['PROVINCE_GRID seed=232 open=1']
    for bank in (1,0):
        rows.extend([f'PROVINCE_SITE falls={bank} reach=1',
                     'PROVINCE_BODY entered=1 actor=91 floor=42 foot=500500,0,100 radius=42 half=96'])
        for i in range(1,9 if bank else 3):
            x=500500+min(i-1,5)*40*bank
            first=int(i>5)
            rows.append(f'PROVINCE_BODY sample={i*4} actor=91 floor=42 grounded=1 blocked=0 first={first} '
                        f'position={x},0,198 lens={0 if first else -325},0,60')
        rows.append(f'PROVINCE_BODY returned=1 actor=91 samples={i*4} travel_cm={200*bank} exact=1')
    return '\n'.join(rows+['PROVINCE_WALK exit=1 steps=1 restored=1'])


class Body(unittest.TestCase):
    def test_routes(self):
        actions=route([232,204,17437],True,True,True,True,True).split(',')
        clocks=[int(x.split(':')[0]) for x in actions]
        self.assertEqual(clocks,sorted(set(clocks)))
        for key,n in [('E',9),('V',3),('F',6),('K',3),('T',6)]:
            for verb in ('Hold','Lift'):
                self.assertEqual(sum(x.endswith(' '+verb+key) for x in actions),n)
        self.assertNotIn('HoldE',route([232]))

    def test_receipt(self):
        text=control()
        inspect(text,[232])
        occupied=text.replace('PROVINCE_BODY entered','PROVINCE_HOME blocked=1 actor=91\nPROVINCE_BODY entered').replace('exact=1','exact=0')
        inspect(occupied,[232],True)
        for invalid in (text,occupied.replace("blocked=1","blocked=0",1),occupied.replace("exact=0","exact=1",1)):
            with self.assertRaises(AssertionError):
                inspect(invalid,[232],True)
        for a,b in [('returned=1','returned=0'),('grounded=1','grounded=0'),('blocked=0','blocked=1'),
                    ('actor=91','actor=92'),('floor=42','floor=74'),('sample=8','sample=4'),
                    ('half=96','half=16'),('travel_cm=200','travel_cm=45'),
                    ('position=500540','position=500700'),('0,0,60','0,0,nan'),
                    ('restored=1','restored=0'),('seed=232','seed=204'),('first=1','first=0'),
                    ('lens=0,0,60','lens=-325,0,60'),('travel_cm=0','travel_cm=20')]:
            with self.subTest(a=a), self.assertRaises((AssertionError,ValueError)):
                inspect(text.replace(a,b,1),[232])


if __name__=='__main__':
    unittest.main()
