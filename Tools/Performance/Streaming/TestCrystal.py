"""Small synthetic checks of the joins and clock arithmetic. No game or renderer."""
from datetime import datetime, timedelta
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

import CrystalMotion as m
import CrystalPace as p

ROOT=Path(sys.argv[1]) if len(sys.argv)==2 and Path(sys.argv[1]).is_dir() else Path(__file__).resolve().parents[3]


class Motion(unittest.TestCase):
    def setUp(self):
        self.api=m.readers(ROOT)
        self.views={}
        self.buffers={}
        for f in range(10,13):
            self.views[f,1]=dict(primary='0,0,1600,900',secondary='1600,900',output='0,0,1600,900',
                                 target='1600,900',scale='1',overscan='1',crop='1',dynamic='1',
                                 aa='4',method='1',historyPct='200',historySamples='16',blur='0',blurShow='1',
                                 blurQuality='4',focus='0',dofQuality='0',dofShow='0',hdr='0',hdrTarget='0',
                                 cut='0',mode='2',dpi='1')
            self.buffers[f]=dict(size='1600,900',format='18')

    def check(self):
        return m.raster(range(10,13),self.views,self.buffers,self.api[0])[1]

    def test_input(self):
        d=self.check()
        self.assertTrue(d['tsr'] and d['native_input'])
        for view in self.views.values():
            view.update(primary='0,0,1336,751')
        d=self.check()
        self.assertFalse(d['native_input'])
        self.assertTrue(d['tsr'])
        self.views[11,1].update(blur='.12')
        self.assertEqual(self.check()['blur_frames'],{0:2,.12:1})

    def test_incomplete(self):
        for field,value in [('primary','1,0,1600,900'),('primary','0,0,1500,900'),('crop','.8'),
                            ('dynamic','2'),('target','1200,720'),('aa','2'),('scale','1.2')]:
            with self.subTest(field=field),patch.dict(self.views[11,1],{field:value}),self.assertRaises(ValueError):
                self.check()
        with patch.dict(self.views,{(11,2):self.views[11,1]}),self.assertRaises(ValueError):
            self.check()
        self.buffers.pop(11)
        with self.assertRaises(ValueError):
            self.check()

    def test_signed_vectors(self):
        parts=m.split((4,-4),(0,2),(1,0),(.5,-.5),(2,3))
        self.assertEqual(parts,dict(camera=(8,-12),transform=(-8,18),deformation=(2,-6),residual=(-1,-1.5)))

    def test_stop(self):
        d=m.drift({1:dict(eye='0,0,0',aim='179,1,0'),2:dict(eye='3,4,0',aim='-179,1,0')},1,2,self.api[0])
        self.assertEqual((d['max_eye_cm'],d['max_abs_pitch_deg']),(5,2))


class Cost(unittest.TestCase):
    def take(self,dt,stutter=None):
        h=['EVENTS',*p.w.MAIN,'GPU/VolumetricFog']
        rows=[['',dt,8,5,7,3,.8] for _ in range(1200)]
        if stutter:
            rows[stutter-1][1]=70
        edges=[10,138,139,678]
        stamps={n:datetime(2026,1,1)+timedelta(milliseconds=sum(r[1] for r in rows[:n-1])) for n in edges}
        return p.travel(h,rows,edges,stamps)

    def test_steady(self):
        d=self.take(1000/60)
        self.assertTrue(d['elapsed_match'])
        hold=d['phases']['brake_and_hold']
        self.assertEqual(hold['rows'],[678,868])
        self.assertEqual(hold['counters']['GPU/VolumetricFog']['n'],191)
        self.assertIsNone(hold['counters']['GPUMem/LocalUsedMB'])
        self.assertEqual(hold['misses'][90]['engine'],191)

    def test_wrong_distance_and_hitch(self):
        self.assertFalse(self.take(12)['elapsed_match'])
        d=self.take(1000/60,150)
        self.assertFalse(d['elapsed_match'])
        self.assertEqual(d['phases']['held']['worst_row'],150)
        self.assertEqual(d['phases']['held']['frames']['over_50_ms'],1)
        self.assertEqual(p.crossing([10,100,8],1,50),2)
        for bad in [[10,None,100],[20,15]]:
            with self.assertRaises(ValueError):
                p.crossing(bad,1,50)

    def test_join(self):
        def stamp(i,msg):
            return f'[2026.01.01-00.00.01:123][{(i+1)%1000}]Log: {msg}\n'
        def edge(i):
            return stamp(i,f'CsvExecCommand : key" [Frame {i}]')
        data=edge(410)+''.join(stamp(n,p.FIELDS[k]) for n,k in zip((434,434,436,748),list(p.FIELDS)[:4]))
        data+=edge(951)+stamp(1012,p.FIELDS['litter'])+edge(1280)+stamp(2100,'Capture Stop requested')
        self.assertEqual(p.readiness(data,2100)['litter'],1012)
        for bad in (data.replace(edge(951),'').replace(edge(1280),''),data.replace('[13]','[300]')):
            with self.assertRaises(ValueError):
                p.readiness(bad,2100)

    def test_visit(self):
        commands=p.w.EDGES[:12]+list(enumerate(p.QUERIES,800))+[
            (951,'Input.+key W'),(1079,'Input.+key V'),(1080,'Input.-key V'),(1619,'Input.-key W')]
        def line(n,msg):
            t=datetime(2026,1,1)+timedelta(seconds=n/60.)
            return f"[{t:%Y.%m.%d-%H.%M.%S}:{t.microsecond//1000:03}][{(n+1)%1000}]Log: {msg}\n"
        items={n:f'CsvExecCommand : {k}" [Frame {n}]' for n,k in commands}
        items.update({433:'GENESIS_ISLAND digest=845b1ddb vertices=66049',
                      434:'WILDWOOD_FOREST digest=845b1ddb trees=8922 bodies=8594 outside=8598 groups=13 ids=2f28620e5b94821d',
                      436:'VERDANT_ARRIVAL placed=1 fallback=0 wait_s=0.413',
                      738:'WILDWOOD_FLOOR roots=16135 outside=15395 trunks=8594 lupines=120 faces=48150 patches=48',
                      1012:'WILDWOOD_LITTER bound=1 frames=94',2100:'Capture Stop requested'})
        log=('Metadata set : csvid="'+'A'*32+'"\nUPLANDS digest=845b1ddb x\n'
             'WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890\n'
             'Applying CVar settings from Section [ShadowQuality@3]\n'
             +''.join(line(n,k) for n,k in sorted(items.items()))
             +''.join(f'[stamp] {q} = "0" LastSetBy: Constructor\n' for q in p.QUERIES)+'LogExit: Exiting.')
        extra={'resx','resy','execcmds','csvexeccmds','csvcategories'}
        cmd=('game '+' '.join('-'+k for k in sorted(p.CLEAN-extra))+' -ResX=1600 -ResY=900 -csvCategories=GPUMem '
             '-ExecCmds="DisableAllScreenMessages,CsvProfile FRAMES=2100" -csvExecCmds="'
             +','.join(f'{n}:{k}' for n,k in commands)+'"')
        def read(path,expected_id,check_command):
            self.assertEqual(expected_id,'A'*32)
            check_command(cmd)
            data=[['',1000/60,9,8,6,2] for _ in range(2100)]
            for n,k in commands:
                data[n-1][0]='CsvExecCommand : '+k+'##0.2'
            return ['EVENTS',*p.w.MAIN],data,[]
        cfg={k:'test' for k in p.w.CONTEXT}
        cfg.update({'systemresolution.resx':'1600','systemresolution.resy':'900','vsyncenabled':'0'})
        with patch.object(Path,'read_text',return_value=log),patch.object(p.w.Capture,'read_csv',read), \
                patch.object(p.w,'metadata',return_value=(cfg,(1,2))):
            d=p.visit(Path(__file__),None)
            self.assertTrue(d['readiness_overlaps_walk'] and d['elapsed_match'])
            self.assertEqual(d['primary'],'unverified')
            cmd+=' -LivingCanopy'
            with self.assertRaises(ValueError):
                p.visit(Path(__file__),None)
            observed=p.visit(Path(__file__),None,living=True,
                              observe=lambda t,h,r,a: (len(r),a['edges'][0]))
            self.assertEqual(observed['observation'],(2100,951))
            cmd+=' -O11MotionSplit'
            with self.assertRaises(ValueError):
                p.visit(Path(__file__),None,living=True)

    def test_no_diagnostic(self):
        for flag in ('-Deterministic','-fps=60','-RadianceReview','-ProfileGPU'):
            with self.assertRaises(ValueError):
                p.w.switches('-csvGpuStats -csvCategories=GPUMem -ExecCmds="CsvProfile FRAMES=2100" '
                             '-csvExecCmds="951:Input.+key W" '+flag,False,
                             edges=[(951,'Input.+key W')],frames=2100)


if __name__=='__main__':
    unittest.main(argv=[sys.argv[0]])
