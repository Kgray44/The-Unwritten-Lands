"""Support math and retrieval checks. No live wood, shadows or collisions are asserted."""
from dataclasses import replace
from math import sqrt
from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[3]))
from Tools.Verdant.Aesthetica import WoodContact as W

KEY = W.Ticket(41,0x54530107,0x845b1ddb,0x37f8dcdcd38c090e,8,1,130)
POINT = W.Support(KEY,801,0,0.,0.,12.,.25,.65,-.03,True)


def ramp(a,b,x):
    t = max(0.,min(1.,(x-a)/(b-a)))
    return t*t*(3.-2.*t)


def impact(sheet,x,y,z,normal=(0.,0.,1.),width=.0035,key=KEY):
    # CPU equivalent of the decoded support envelope at unit ground eligibility.
    footprint = rot = edge = 0.
    for a,b,c,r,d,n,t in W.query(sheet,key,x,y):
        gap = abs(sum(k*s for k,s in zip((x-a,y-b,z-c),normal)))
        tol = .015+.04*r
        seat = 1.-ramp(tol,3.*tol,gap)
        length = sqrt((x-a)**2+(y-b)**2)
        skin = (1.-ramp(.80*r,.39 if n else 1.2*r+.10,length))*(1.-ramp(.021,.068,width))
        core = (1.-ramp(.58*r,.96*r,length))*(1.-ramp(.008,.035,width))
        if n:
            core *= ramp(.00015,.003,min(t,1.-t))
        footprint = max(footprint,seat*skin)
        rot = max(rot,seat*skin*d)
        edge = max(edge,seat*core)
    return footprint,rot,edge


class ContactTests(unittest.TestCase):
    def test_support(self):
        # Separate point supports. Never infer a keel from spacing alone.
        p = [replace(POINT,x=.5+.5*k,ordinal=k,grounded=k not in (3,4,5,10),
                     clearance=.018 if k==7 else -.03) for k in range(11)]
        sheet = W.pack(KEY,p)
        self.assertEqual(sheet.pixels,W.pack(KEY,reversed(p)).pixels)
        self.assertEqual(len(sheet.pixels),475136)
        self.assertIsNone(replace(sheet,pixels=sheet.pixels[1:]).read(KEY))
        for k,v in enumerate(p):
            hit,rot,edge = impact(sheet,v.x,v.y,v.floor_z)
            if k in (3,4,5,7,10):
                self.assertEqual((hit,rot,edge),(0.,0.,0.))
            else:
                self.assertEqual((hit,edge),(1.,1.))
                self.assertAlmostEqual(rot,.65,delta=1./510.)
        self.assertEqual(impact(sheet,.5,0.,12.10),(0.,0.,0.))
        self.assertEqual(impact(sheet,.5,0.,12.,width=.068),(0.,0.,0.))
        self.assertEqual(impact(sheet,.5,.401,12.),(0.,0.,0.))
        self.assertGreater(impact(sheet,.5,.29,12.)[0],0.)
        self.assertEqual(impact(sheet,.5,.29,12.)[2],0.)

    def test_keel(self):
        event = KEY.terrain<<32|0x60004001
        cert = {event:452}
        p = [replace(POINT,event=event,x=k*.5-1.9,y=3.97,ordinal=k,radius=.035) for k in range(11)]
        sheet = W.pack(KEY,p,certified=cert)
        self.assertEqual(sheet.pixels,W.pack(KEY,reversed(p),certified=cert).pixels)
        # Includes part of a certified strip that crosses a cell boundary.
        for x in (-1.86,-.00001,.00001,.35,2.91):
            self.assertEqual(impact(sheet,x,3.97,12.)[2],1.)
            self.assertEqual(impact(sheet,x,4.005,12.)[2],0.)
            self.assertGreater(impact(sheet,x,4.23,12.)[0],0.)
            self.assertEqual(impact(sheet,x,4.37,12.)[0],0.)
            self.assertEqual(impact(sheet,x,3.97,12.,width=.035)[2],0.)
        self.assertEqual(impact(sheet,-1.901,3.97,12.)[2],0.)
        self.assertEqual(impact(sheet,3.101,3.97,12.)[2],0.)
        for changes in (dict(x=.4),dict(floor_z=12.08),dict(decay=.03),dict(radius=.08),
                        dict(grounded=False),dict(clearance=.02),dict(clearance=-.051)):
            with self.assertRaises(ValueError):
                W.pack(KEY,p[:5]+[replace(p[5],**changes)]+p[6:],certified=cert)
        with self.assertRaises(ValueError):
            W.pack(KEY,p[:5]+p[6:],certified=cert)
        with self.assertRaises(ValueError):
            W.pack(KEY,p,certified={event:205})
        with self.assertRaises(ValueError):
            bad = replace(KEY,terrain=1)
            W.pack(bad,[replace(q,ticket=bad) for q in p],certified=cert)

    def test_no_grants(self):
        # 2e74f668 full mixed population. Zero granted events must have no
        # binding and no sheet allocation, even with the correct world key.
        from unittest.mock import patch
        with patch.object(W,"bytearray",create=True) as alloc:
            for rows in ([],[replace(POINT,grounded=False)],[replace(POINT,clearance=.01)]):
                with self.assertRaisesRegex(ValueError,"No admitted grounded support"):
                    W.pack(KEY,rows)
            alloc.assert_not_called()
        sheet = W.pack(KEY,[POINT])
        self.assertIsNone(replace(sheet,count=0).read(KEY))

    def test_identity(self):
        sheet = W.pack(KEY,[POINT])
        for name,v in vars(KEY).items():
            stale = replace(KEY,**{name:v+1})
            self.assertIsNone(W.query(sheet,stale,0.,0.))
            with self.assertRaises(ValueError):
                W.pack(KEY,[replace(POINT,ticket=stale)])
            with self.assertRaises(ValueError):
                W.pack(replace(KEY,**{name:0}),[POINT])
        self.assertIsNone(W.query(sheet,KEY,513.,0.))
        for bad in (dict(x=float("nan")),dict(y=-513.),dict(radius=0.),dict(decay=-.1),
                    dict(floor_z=224.),dict(clearance=float("inf")),dict(grounded=1)):
            with self.assertRaises(ValueError):
                W.pack(KEY,[replace(POINT,**bad)])
        with self.assertRaises(ValueError):
            W.pack(KEY,[POINT,POINT])
        with self.assertRaises(ValueError):
            W.pack(KEY,[POINT],certified={194:451})

    def test_grid(self):
        # Compare every duplicate at the origin, a signed four-metre cell
        # corner and both island edges. Test stable encoding on a tilted seat.
        for x,y in ((-.00009,.00007),(-276.002,-47.998),(-512.,-512.),(512.,512.)):
            p = replace(POINT,x=x,y=y,radius=.246,floor_z=12.001)
            sheet = W.pack(KEY,[p])
            centre, = W.query(sheet,KEY,x,y)
            for i,limit in enumerate((.5/4096.,.5/4096.,.5/256.,.0025,1./510.)):
                self.assertLessEqual(abs(centre[i]-(x,y,p.floor_z,p.radius,p.decay)[i]),limit)
            for dx in (-.1,.1):
                for dy in (-.1,.1):
                    if max(abs(x+dx),abs(y+dy))<=512.:
                        self.assertEqual(W.query(sheet,KEY,x+dx,y+dy),[centre])
                        self.assertEqual(impact(sheet,x+dx,y+dy,12.+.75*dx,(-.6,0.,.8))[0],1.)
        p = [replace(POINT,event=i+1) for i in range(W.MAX_BIN)]
        with self.assertRaises(ValueError):
            W.pack(KEY,p+[POINT])
        # A global overflow fails even with one support per bin.
        with self.assertRaises(ValueError):
            W.pack(KEY,(replace(POINT,event=i+1,x=(i%128)*4.-254.,y=(i//128)*4.-62.)
                        for i in range(W.MAX_RECORDS+1)))
        self.assertEqual(impact(W.pack(KEY,p),0.,0.,12.),
                         impact(W.pack(KEY,[POINT]),0.,0.,12.))

    def test_shader(self):
        src = Path(__file__).resolve().parents[3]/"Content/UnwrittenLands/Verdant/Aesthetica/Mulch/M_Mulch.uasset"
        body, = [x.decode("ascii") for x in src.read_bytes().split(b"\0") if b"float vkMat" in x]
        floor = W.ForestFloor.derive(body)
        study = W.study(body)
        self.assertEqual(study.replace(W.CONTACT,""),floor)
        self.assertEqual(study.count("FfContact.Load("),5)
        self.assertNotIn("FfContact.Sample",study)
        self.assertIn(f"fwW=={W.SIZE}u && fwH=={W.ROWS}u",study)
        self.assertIn(f"fwStart+fwRun.z<={W.MAX_RECORDS}u",study)
        self.assertLess(study.index("float ffSupport ="),study.index(W.CONTACT))
        self.assertNotIn("FfContact",floor)
        self.assertNotIn("FfContact",study.split(W.ForestFloor.END)[1])
        self.assertIn("fwRun.z<="+str(W.MAX_BIN)+"u",study)


if __name__=="__main__":
    unittest.main(verbosity=2)
