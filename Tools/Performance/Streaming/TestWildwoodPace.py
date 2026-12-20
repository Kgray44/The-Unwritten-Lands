"""Small control and timing fixtures. No renderer, capture or benchmark."""
import unittest
import WildwoodPace as w


def row(n,msg):
    return f'[stamp][{(n+1)%1000:3}]Log: {msg}\n'


def log():
    text=('Metadata set : csvid="'+'A'*32+'"\nUPLANDS digest=845b1ddb \n'
          'VERDANT_ARRIVAL placed=1 fallback=0\nWILDWOOD_CANOPY parents=3 snapshot=d\n'
          'WILDWOOD_FOREST digest=845b1ddb trees=3 bodies=2 outside=0 groups=1 ids=f\n')
    for k in ('Shadow','Effects','GlobalIllumination','PostProcess'):
        text+=f'Applying CVar settings from Section [{k}Quality@3]\n'
    for n,c in w.EDGES:
        text+=row(n,f'CsvExecCommand : {c}" [Frame {n}]')
        if n==528:
            text+=row(650,'WILDWOOD_LITTER bound=1 frames=90')
            text+=row(735,'WILDWOOD_FLOOR roots=6 outside=1 trunks=2 lupines=2 faces=6 patches=3')
        if n==994:
            text+=row(n,'GENESIS_WIND rising=1 air=0.000 sea=0.000')
    return text+'LogExit: Exiting.'


def args(extra=''):
    seq=','.join(f'{n}:{k}' for n,k in w.EDGES)
    return w.switches(f'game -csvGpuStats -csvCategories=GPUMem -ExecCmds="CsvProfile FRAMES=1360" -csvExecCmds="{seq}"'+extra,False)[0]


def arm(second):
    rows=[['',16,10,8,9,3] for _ in range(1360)]
    if second:
        rows[957][1]=51
        rows[958][1]=21
        rows[1245][1]=100
    return dict(header=['EVENTS',*w.MAIN],rows=rows,ident=str(second),span=(14,24) if second else (1,12),
                world=w.route(log())[1],fixed=False,movement=(),args=args(' -RadianceSun' if second else ''),
                config={'systemresolution.resx':'100','systemresolution.resy':'60'})


class Check(unittest.TestCase):
    def test_windows_and_tails(self):
        pair=w.compare(arm(False),arm(True),['RadianceSun'])
        phases=pair['trial']['phases']
        route=phases['route']
        self.assertEqual(sum(x['frames']['n'] for k,x in phases.items() if k!='route'),288)
        self.assertEqual(route['frames']['n'],288)
        self.assertEqual(route['frames']['maximum'],51)
        self.assertEqual(route['frames']['over_50_ms'],1)
        self.assertEqual(route['longest_miss'],2)
        self.assertEqual(route['frames']['p99'],16)
        self.assertEqual(pair['trial_minus_control']['route']['over_budget'],2)
        self.assertIsNone(pair['trial']['usage_to_budget'])
        self.assertNotIn('trial',w.compare(arm(False),arm(True),['RadianceSun'],True))

    def test_late_or_wrong(self):
        w.route(log())
        for before,after in [('845b1ddb','aaaa0000'),('[736]', '[959]'),('bound=1','bound=0'),
                             ('[Frame 993]', '[Frame 995]'),('rising=1','rising=0'),
                             ('Input.+key S','Input.+key W'),('LogExit','RAD_VIEW\nLogExit')]:
            with self.subTest(before=before),self.assertRaises(ValueError):
                w.route(log().replace(before,after))

    def test_contaminated(self):
        for flag in ('-Deterministic','-fps=24','-benchmark','-UseFixedTimeStep','-MotionStart=958',
                     '-RadianceReview','-Trace=cpu','-ProfileGPU','-csvGpuStats'):
            with self.subTest(flag=flag),self.assertRaises(ValueError):
                args(' '+flag)

    def test_mismatches(self):
        b=arm(True)
        for change in [dict(ident='False'),dict(span=(11,21)),dict(args=args(' -RadianceSun -ResX=111')),
                       dict(movement=('changed',)),dict(config={}),dict(fixed=True),dict(world=('other',)),
                       dict(header=['EVENTS',*w.MAIN,'FrameTime'])]:
            with self.subTest(k=list(change)),self.assertRaises(ValueError):
                w.compare(arm(False),dict(b,**change),['RadianceSun'])
        for invalid in (0,None,float('nan'),float('inf'),-2):
            b['rows'][1001][2]=invalid
            with self.assertRaises(ValueError):
                w.compare(arm(False),b,['RadianceSun'])


if __name__=='__main__':
    unittest.main()
