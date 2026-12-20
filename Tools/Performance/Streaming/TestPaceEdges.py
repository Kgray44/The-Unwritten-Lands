"""Offline paced BookRoute sequence checks. No input, renderer, disk or process."""
from datetime import datetime, timedelta
from pathlib import Path
import unittest
from unittest.mock import patch

import CrystalPace as p
import PaceEdges as edge


def fixture():
    commands=p.w.EDGES[:12]+list(enumerate(p.QUERIES,900))+[(951,'Genesis.BookRoute TimedWalk')]
    def line(n,msg):
        t=datetime(2026,1,1)+timedelta(seconds=n/60)
        return f"[{t:%Y.%m.%d-%H.%M.%S}:{t.microsecond//1000:03}][{(n+1)%1000:3}]Log: {msg}\n"
    items={n:line(n,f'CsvExecCommand : {k}" [Frame {n}]') for n,k in commands}
    visit='B'*32
    items.update({n:line(n,value) for n,value in (
        (433,'GENESIS_ISLAND digest=845b1ddb vertices=66049'),
        (434,'WILDWOOD_FOREST digest=845b1ddb trees=8922 bodies=8594 outside=8598 groups=13 ids=2f28620e5b94821d'),
        (436,'VERDANT_ARRIVAL placed=1 fallback=0 wait_s=0.413'),
        (529,'WOODLAND_INPUT id='+visit+' restore=0 elapsed_ms=3200 frame=530'),
        (738,'WILDWOOD_FLOOR roots=16135 outside=15395 trunks=8594 lupines=120 faces=48150 patches=48'),
        (1012,'WILDWOOD_LITTER bound=1 frames=94'),(2100,'Capture Stop requested'))})
    extra={'resx','resy','execcmds','csvexeccmds','csvcategories'}
    cmd=('game '+' '.join('-'+k for k in sorted(p.CLEAN-extra))+' -O11PaceWalk -ResX=1600 -ResY=900 '
         '-csvCategories=GPUMem -ExecCmds="DisableAllScreenMessages,CsvProfile FRAMES=2100" -csvExecCmds="'
         +','.join(f'{n}:{k}' for n,k in commands)+'"')
    rows=[['',1000/60,10,9,6,2] for _ in range(2100)]
    for n,k in commands:
        rows[n-1][0]='CsvExecCommand : '+k+'##0.2;'
    for i,n in enumerate([951,1079,1080,1619,1810]):
        rows[n-1][0]+=f'O11Walk{i}##0.3'
        x=[0,896,903,4764,4782][i]
        speed=430 if i in (1,2,3) else 0
        items[n]=items.get(n,'')+line(n,f'CSVEvent "O11Walk{i}" [Frame {n}]')+line(n,
            f'O11_TRAVEL step={i} row={n} visit={visit} ms={(n-951)*1000/60:.6f} cm={x},0,155 '
            f'speed={speed} yaw=0 pitch=0 first={int(i>1)}')
    log=('Metadata set : csvid="'+'A'*32+'"\nUPLANDS digest=845b1ddb x\n'
         'WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890\n'
         'Applying CVar settings from Section [ShadowQuality@3]\n'
         +''.join(v for n,v in sorted(items.items()))
         +''.join(f'[stamp] {q} = "0" LastSetBy: Constructor\n' for q in p.QUERIES)+'LogExit: Exiting.')
    return log,cmd,rows


def run(log,cmd,rows):
    def read(path,expected_id,check_command):
        check_command(cmd)
        return ['EVENTS',*p.w.MAIN],rows,[]
    cfg={k:'test' for k in p.w.CONTEXT}
    cfg.update({'systemresolution.resx':'1600','systemresolution.resy':'900','vsyncenabled':'0'})
    with patch.object(Path,'read_text',return_value=log),patch.object(p.w.Capture,'read_csv',read), \
            patch.object(p.w,'metadata',return_value=(cfg,(1,2))):
        return p.visit(Path(__file__),None,clocked=True)


class Clocked(unittest.TestCase):
    def test_join(self):
        a=run(*fixture())
        self.assertEqual(a['arrival']['events']['litter'],1012)
        self.assertTrue(a['readiness_overlaps_walk'] and a['elapsed_match'])
        self.assertEqual(a['travel_proof']['forward_cm'],4764)
        self.assertFalse(a['travel_proof']['withheld'])

    def test_wrong(self):
        log,cmd,rows=fixture()
        for a,b in [('O11Walk0','O11Walk1'),('step=4','step=5'),('visit=B','visit=C'),
                    ('row=1080','row=1081'),('speed=430','speed=nan'),('O11_TRAVEL step=0','O11_WALK_REJECT step=0')]:
            self.assertIn(a,log)
            with self.subTest(bad=a),self.assertRaises(ValueError):
                run(log.replace(a,b,1),cmd,rows)
        for bad in [cmd.replace(' -O11PaceWalk',''),cmd+' -O11CanopyAudit',cmd+' -Deterministic']:
            with self.assertRaises(ValueError):
                run(log,bad,rows)
        rows[1618][0]=''
        with self.assertRaises(ValueError):
            run(log,cmd,rows)

    def test_different_distance(self):
        log,cmd,rows=fixture()
        good=run(log,cmd,rows)['travel_proof']
        for a,b in [('cm=4764','cm=4720'),('cm=4764','cm=9'),('ms=2133','ms=2100'),('speed=430','speed=0'),
                    ('yaw=0','yaw=8'),('first=1','first=0')]:
            self.assertIn(a,log)
            trial=run(log.replace(a,b),cmd,rows)['travel_proof']
            self.assertTrue(edge.compare(good,trial)['withheld'])
        self.assertFalse(edge.compare(good,good)['withheld'])

    def test_hitch(self):
        log,cmd,rows=fixture()
        rows[1233][1]=91.
        data=run(log,cmd,rows)
        self.assertFalse(data['elapsed_match'])
        self.assertTrue(data['travel_proof']['withheld'])
        self.assertEqual(data['phases']['held']['worst_row'],1234)


if __name__=='__main__':
    unittest.main()
