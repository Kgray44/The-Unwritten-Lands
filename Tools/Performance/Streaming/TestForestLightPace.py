"""Only synthetic timing/profile records. No player settings or writes."""
import unittest
from pathlib import Path
from unittest.mock import patch

import ForestLightPace as f
from TestWildwoodPace import row

w=f.w
EDGES=w.EDGES[:12]+list(enumerate(('t.MaxFPS','r.VSync','r.DynamicRes.OperationMode',
                                    'r.ScreenPercentage','r.SecondaryScreenPercentage.GameViewport'),1450))


def sample(late=False):
    text=('Metadata set : csvid="'+'B'*32+'"\nUPLANDS digest=845b1ddb \n'
          'VERDANT_ARRIVAL placed=1 fallback=0\nWILDWOOD_CANOPY parents=3 snapshot=aaa\n'
          'WILDWOOD_FOREST digest=845b1ddb trees=3 bodies=2 outside=0 groups=1 ids=abc\n'
          'Applying CVar settings from Section [ShadowQuality@3]\n')
    def edge(n,key):
        return row(n,f'CsvExecCommand : {key}" [Frame {n}]')
    for n,c in EDGES[:12]:
        text+=edge(n,c)
    text+=row(713,'WILDWOOD_LITTER bound=1 frames=45')
    floor='WILDWOOD_FLOOR roots=6 outside=1 trunks=2 lupines=2 faces=6 patches=3'
    if not late:
        text+=row(735,floor)
    for n,c in EDGES[12:]:
        text+=edge(n,c)+f'[stamp][{n-999}]{c} = "0" LastSetBy: Constructor\n'
    if late:
        text+=row(1735,floor)
    return text+row(2100,'Capture Stop requested')+'LogExit: Exiting.'


def fake(command, step=0):
    def read(path,expected_id,check_command):
        check_command(command)
        data=[['',13,10,5,6,3] for _ in range(2100)]
        for n,c in EDGES:
            data[n-1][0]='CsvExecCommand : '+c+'##0.2'
        for n in [1616,1617,2048,2049]:
            data[n-1][1]=17+step
        return ['EVENTS',*w.MAIN],data,[]
    cfg={'systemresolution.resx':'1600','systemresolution.resy':'900','targetframerate':'165','vsyncenabled':'0'}
    with patch.object(w.Capture,'read_csv',read),patch.object(w,'metadata',return_value=(cfg,(20,30))), \
            patch.object(Path,'read_text',return_value=sample()):
        return f.visit(Path(__file__),None)


CMD=('game -RenderOffscreen -ResX=1600 -ResY=900 -ExitAfterCsvProfiling -csvGpuStats -csvCategories=GPUMem '
     '-ExecCmds="DisableAllScreenMessages,CsvProfile FRAMES=2100" -csvExecCmds="'+
     ','.join(f'{n}:{k}' for n,k in EDGES)+'"')


class Check(unittest.TestCase):
    def test_pair(self):
        a=fake(CMD)
        b=fake(CMD+' -RadianceShafts',4)
        b.update(ident='A'*32,span=(45,55))
        r=f.compare(a,b)
        self.assertEqual(r['requested'],['control','shafts'])
        self.assertEqual(r['readiness'][0],[[735],[713]])
        self.assertEqual(r['t_max_fps'],(0,'Constructor'))
        self.assertEqual(r['metadata_target_only'],'165')
        self.assertEqual(r['right']['phases']['route']['frames']['n'],432)
        self.assertEqual(r['right']['phases']['route']['frames']['over_budget'],2)
        self.assertEqual(r['right_minus_left']['route']['maximum'],4)
        self.assertEqual(r['right_minus_left']['middle']['maximum'],0)
        for change in [dict(ident=a['ident']),dict(span=(15,25)),dict(settings={}),dict(args={}),dict(world=())]:
            with self.assertRaises(ValueError):
                f.compare(a,dict(b,**change))

    def test_adaptive_and_evening(self):
        arm=fake(CMD+' '+' '.join('-'+s for s in (*f.TRIALS,'radianceforest')))
        self.assertEqual(arm['label'],'adaptive')
        evening=sample().replace('[stamp][714]',row(581,'CsvExecCommand : Input.+key T" [Frame 581]')+
                                 row(584,'CsvExecCommand : Input.-key T" [Frame 584]')+'[stamp][714]')
        with self.assertRaises(ValueError):
            f.controls(evening)
        ready=row(1280,'GENESIS_LIGHT evening=1 pitch=-8.00 yaw=144.00')
        self.assertEqual(f.controls(evening.replace('[stamp][451]',ready+'[stamp][451]',1))['ready'][-1],[1280])
        with self.assertRaises(ValueError):
            f.controls(evening.replace('[stamp][101]',row(1650,'GENESIS_LIGHT evening=1 pitch=-8.00 yaw=144.00')+'[stamp][101]'))

    def test_refusals(self):
        for change in [sample(True),sample().replace('bound=1','bound=0'),
                       sample().replace('t.MaxFPS =','t.Other ='),
                       sample().replace('r.ScreenPercentage','sg.ResolutionQuality'),
                       sample().replace('t.MaxFPS','Input.+key Two'),
                       sample().replace('r.VSync','r.VSync 0'),
                       sample().replace('LogExit:', 'GENESIS_FACE selected=1\nLogExit:'),
                       sample().replace('[101]Log: Capture','[105]Log: Capture')]:
            with self.assertRaises(ValueError):
                f.controls(change)
        for change in [CMD+' -Deterministic',CMD+' -RadianceReview',CMD+' -RadianceGold',
                       CMD.replace('2100','1300'),CMD.replace('1600','1440'),
                       CMD.replace('-ExitAfterCsvProfiling',''),CMD.replace('r.VSync','r.VSync 0')]:
            with self.assertRaises(ValueError):
                fake(change)


if __name__=='__main__':
    unittest.main()
