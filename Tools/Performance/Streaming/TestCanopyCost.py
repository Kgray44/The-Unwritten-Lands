"""Small synthetic counterexamples. Optional closed archives are read-only."""
import copy
from pathlib import Path
import sys
import unittest
from unittest.mock import patch

import CanopyCost as c

CORE=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parents[3]
EVIDENCE=Path(sys.argv[2]) if len(sys.argv)>2 else None


def fixture(living):
    others=[('Other'+str(i),210+i//8*7+(i<4)) for i in range(16)]
    trees=c.crowns(living)
    groups=list(trees.items())+[(2000+i,(name,n,(400,300,200,100))) for i,(name,n) in enumerate(others)]
    lines=[]
    for key,(mesh,n,tris) in groups:
        geo='|'.join(f'{t+10},{t},1,{1/(2**i)}' for i,t in enumerate(tris))
        lines.append(f'O11_CANOPY seed=204 version=2 key={key} code={101 if key in trees else 302} '
                     f'mesh={mesh} parent=Wind n={n} read={n} pose={key:08x} same=1 shadow=1 collision=0 '
                     'wpo=1 stop=14500 fade=28000,35000 scale=.720000 bounds=1.080000 extent=222,260,500 '
                     f'lo=35,35,8 hi=35,35,8 nanite=0 tiers=4 geometry={geo}')
    return '\n'.join(lines),sorted(others)


class Canopy(unittest.TestCase):
    def test_same_display(self):
        a=c.audit(fixture(False)[0],False,fixture(False)[1])
        b=c.audit(fixture(True)[0],True,fixture(True)[1])
        b[404]['extent']='224,260,500'
        report=c.check_groups(a,b)
        self.assertEqual(report['ordered_pose_crc_pairs'],22)
        self.assertEqual(report['extent_review'][404]['candidate_cm'],'224,260,500')
        for field,bad in [('parent','Other'),('pose','22222222'),('hi','0,0,0'),('geometry',[])]:
            with self.subTest(field=field),patch.dict(b[405],{field:bad}),self.assertRaises(ValueError):
                c.check_groups(a,b)
        with patch.dict(b[2002],{'extent':'203,100,200'}),self.assertRaises(ValueError):
            c.check_groups(a,b)

    def test_corrupt_group(self):
        text,rows=fixture(True)
        for a,b in [('key=404','key=405'),('read=399','read=398'),('Living_','Canopy_'),
                    ('seed=204','seed=205'),('24128,1','24129,1'),('code=101','code=302'),
                    ('14500','0'),('shadow=1','shadow=0'),('nanite=0','nanite=2'),
                    ('collision=0','collision=1'),('extent=222','extent=nan'),('same=1','same=0')]:
            self.assertIn(a,text)
            with self.subTest(changed=a),self.assertRaises(ValueError):
                c.audit(text.replace(a,b,1),True,rows)
        with self.assertRaises(ValueError):
            c.audit(text.split('\n',1)[1],True,rows)

    def test_changed_holes(self):
        import numpy as np
        x,y,h=[np.array(row,dtype=bool) for row in ([1,1,1,0,0],[1,0,1,0,1],[1,0,0,0,0])]
        d=c.footprint(x,y,h)
        self.assertEqual([d[k] for k in ('net_px','closed_px','opened_px','retained_blocked_px')],[0,1,1,1])
        self.assertEqual(d['changed_of_background_sky'],.5)
        solid=np.ones_like(x)
        self.assertIsNone(c.footprint(solid,solid,solid)['changed_of_background_sky'])
        with self.assertRaises(ValueError):
            c.footprint(x,y,x)

    def test_residency(self):
        h=['GPUMem/LocalBudgetMB','GPUMem/LocalUsedMB','RHI/DrawCalls']
        result=c.submission(h,[[300,220,0],[500,401,110],[0,499,120]],1,3)
        self.assertEqual(result['min_same_row_local_headroom_MB'],80)
        self.assertIsNone(result['GPU/HZB'])
        self.assertEqual(result['RHI/DrawCalls']['n'],2)

    def test_cross_depth(self):
        import numpy as np
        import types
        frames=[1133,1305,1463,1623,1784]
        def measure(path,visible,trial):
            data={}
            for i,f in enumerate(frames):
                stamp=dict(rows='8922',station='A'+str(i),sight='0',eye='0,1,2')
                mask=np.array([True,trial and visible,visible,False],dtype=bool)
                data[f]=stamp,mask
            return data
        fake=types.SimpleNamespace(crossing=measure,paired=lambda a,b:{f:{} for f in a})
        def join(bad=None):
            calls=[]
            for i in range(4):
                living=i>=2
                text,other=fixture(living)
                calls.append(dict(living=living,groups=c.audit(text,living,other),quality=[],young_ids={},
                                  forced_spruce_triangles=[],other_displays=other,readiness={'last_row':750}))
            def change(path,visible,trial):
                data=measure(path,visible,trial)
                if trial and not visible:
                    if bad=='gap':
                        del data[1784]
                    if bad=='background':
                        data[1463][1][2]=True
                    if bad=='moved':
                        data[1623][0]['eye']='0,1,3'
                return data
            with patch.dict(sys.modules,{'CanopyDepth':fake}),patch.object(fake,'crossing',change), \
                 patch.object(c,'read',return_value='WOODLAND_SEATS total=8922 missing=0'), \
                 patch.object(c,'visit',side_effect=calls):
                return c.depth_join(range(4),CORE,True)
        d=join()
        self.assertEqual(list(d['frames']),frames)
        self.assertEqual(d['frames'][1784]['pixel_changes']['closed_px'],1)
        for issue in ['gap','background','moved']:
            with self.subTest(control=issue),self.assertRaises(ValueError):
                join(issue)

    def test_pair(self):
        arm=dict(ident='a',span=(1,2),uncapped_requested=True,elapsed_match=True,readiness_overlaps_walk=False,
                 observation=dict(living=False,quality=[],other_displays=[],young_ids=[],forced_spruce_triangles=[]),
                 device={},requested=[],output=[],settings={},quality=[],forest='',floor='',canopy='',phases={})
        other=copy.deepcopy(arm)
        other.update(ident='b',span=(3,4))
        other['observation']['living']=True
        def compare():
            with patch.object(c.pace,'visit',side_effect=[arm,other]):
                return c.realtime([],[])
        self.assertFalse(compare()['withheld'])
        for f,value in [('uncapped_requested',False),('elapsed_match',False),('readiness_overlaps_walk',True)]:
            with patch.dict(other,{f:value}):
                self.assertTrue(compare()['withheld'])
        for f,value in [('ident','a'),('span',(2,3)),('quality',['FoliageQuality@2']),('output',[800,600])]:
            with patch.dict(other,{f:value}),self.assertRaises(ValueError):
                compare()


@unittest.skipUnless(EVIDENCE,'optional archived controls')
class Archive(unittest.TestCase):
    def test_identity_and_route(self):
        text=c.read(EVIDENCE/'ForestLight168Walk.log')
        a,controls=c.visual(text,c.motion.readers(CORE))
        self.assertEqual(a['anchors']['4']['view'],1091)
        self.assertEqual(a['anchors']['9']['view'],1341)
        self.assertEqual(len(controls),391)
        self.assertEqual(a['readiness']['rows_from_walk'],-202)
        self.assertEqual(a['forced_spruce_triangles'],[137458304,38508166,13665850,2481560])
        self.assertFalse(a['raster']['native_input'])
        for old,new in [('count=1468','count=1500'),('SM_Canopy_Pennon','SM_Living_Pennon'),
                        ('LogInit: Command Line: ','LogInit: Command Line: -LivingCanopy '),
                        ('WOODLAND_INPUT id=26D04B6B','WOODLAND_INPUT id=00000000'),
                        ('2f28620e5b94821d','2f28620e5b94821c'),('WOODLAND_INPUT','MISSED_INPUT')]:
            self.assertIn(old,text)
            with self.subTest(control=old),self.assertRaises(ValueError):
                c.visit(text.replace(old,new,1))

    def test_late_litter(self):
        t=c.read(EVIDENCE/'ForestLight167PBDefault.log')
        timing=c.visit(t)['readiness']
        self.assertEqual(timing['events']['landscape']['csv_row'],738)
        self.assertEqual(timing['events']['litter']['csv_row'],1012)
        self.assertIsNone(timing['rows_from_walk'])


if __name__=='__main__':
    unittest.main(argv=[sys.argv[0]])
