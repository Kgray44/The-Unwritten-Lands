"""No engine launch. Synthetic registration and optional read of a closed stock walk."""
import base64
import zlib
import numpy as np
import GroveLine as line
import unittest
from unittest.mock import patch
import CanopyGroves as g


def arm(active):
    site=dict(active=str(int(active)),prefix=g.PREFIX,poses="09aabbccddee1100",original="896",
              draws="1" if active else "0",offers="3" if active else "0",
              families="1" if active else "0",stems="2" if active else "0")
    shoots=[dict(form="113",ordinal=str(j+111),xyz=f"10,{j*3},9",top="2",radius=".6")
            for j in range(2)] if active else []
    fringe=dict(patches="398" if active else "397",fir="113" if active else "111",
                birch="255",pine="232",beech="298",ids="1122334455667788" if active else g.PREFIX,
                candidates="1007" if active else "1004")
    return dict(GROVE_STAND=[site],GROVE_ROOT=shoots,WOODLAND_FRINGE=[fringe])


class TestGroves(unittest.TestCase):
    def test_control_and_slope(self):
        for enabled in (False,True):
            stand,_,points=g.registered(arm(enabled).get,enabled)
            self.assertEqual(len(points),int(stand["stems"]))
            with self.assertRaises(ValueError):
                g.registered(arm(enabled).get,not enabled)

    def test_refusal(self):
        for tag,field,bad in [
            ("GROVE_STAND","prefix","dead"), ("GROVE_STAND","original","895"),
            ("GROVE_STAND","stems","1"), ("GROVE_STAND","families","2"),
            ("GROVE_STAND","poses","0000000000000000"),
            ("GROVE_ROOT","ordinal","112"), ("GROVE_ROOT","form","201"),
            ("GROVE_ROOT","radius","inf"), ("GROVE_ROOT","top","-1"),
            ("GROVE_ROOT","xyz","10,nan,9"),("WOODLAND_FRINGE","birch","254"),
            ("WOODLAND_FRINGE","ids",g.PREFIX), ("WOODLAND_FRINGE","patches","397")]:
            with self.subTest(tag=tag,field=field),self.assertRaises(ValueError):
                data=arm(True)
                data[tag][0][field]=bad
                g.registered(data.get,True)

    def test_direction(self):
        _,_,points=g.registered(arm(True).get,True)
        eye=dict(xyz_cm="0,0,1050",stop="1",direction="0,0",fov="90")
        self.assertGreater(g.reach(eye,points)["possibleOf90"],0)
        for change in (dict(direction="0,180"),dict(xyz_cm="0,0,1200"),dict(xyz_cm="-1100,0,1050")):
            self.assertEqual(g.reach(dict(eye,**change),points)["possibleOf90"],0)
        self.assertEqual(g.reach(eye,points*2),g.reach(eye,points) | {"within20m":4})

    def test_real_projection_math(self):
        stamp=dict(c="1,0,0",u="0,1,0",v="0,0,.5625",jitter="0,0",sight="1")
        x=(np.arange(1600)+.5)/800-1
        # All opaque rays are five metres from the eye, with a 10 cm near plane.
        raw=(np.sqrt(1+x*x+(.5/800)**2)/50).astype("<f4")
        raw[:50]=0
        mask=np.zeros((900,1600),bool)
        mask[450]=raw>0
        buf=raw.tobytes()
        parts=[dict(key="11",at=i,bits=base64.b64encode(buf[i:i+768])) for i in range(0,len(buf),768)]
        head=dict(row="450",key="11",iw="0,0,.1,0",crc=zlib.crc32(buf))
        d,w=line.unpack(stamp,head,parts,mask)
        np.testing.assert_allclose(d[50:],5.,atol=1.e-6)
        self.assertTrue(np.isinf(d[:50]).all())
        self.assertGreater(w[800],w[1]*1.99)
        for h,p,m in ((dict(head,crc=0),parts,mask),(dict(head,iw="0,0,-1,0"),parts,mask),
                      (head,parts[1:],mask),(head,parts[::-1],mask),(head,parts,~mask)):
            with self.assertRaises(ValueError):
                line.unpack(stamp,h,p,m)

    def test_open_and_closed_are_separate(self):
        stamp=dict(frame=1454,gust=".5",shoots=17)
        w=np.ones(4)*.25
        a={2:(stamp,np.array([1.,12.,13.,45.]),w)}
        b={2:(dict(stamp,gust=".6"),np.array([9.,5.,28.,45.]),w)}
        row,=line.compare(a,b)
        self.assertFalse(row["hemMatched"])
        self.assertEqual(row["5m"],dict(beyondBefore=75.,beyondAfter=75.,newlyBlocked=25.,newlyOpen=25.))
        self.assertEqual(row["20m"]["newlyOpen"],25.)
        b[2][0]["shoots"]=18
        with self.assertRaises(ValueError):
            line.compare(a,b)

    def test_pose_receipts(self):
        points=[]
        sets=[]
        for layer,n,key in ((0,3667,"d350b4ec057a5a73"),(1,896,g.PREFIX)):
            points.extend(dict(layer=str(layer),id=str(len(points)+1),source=str(i),ordinal=str(i),
                               code="113",group="0",extra="0") for i in range(n))
            sets.append(dict(layer=str(layer),count=str(n),original=str(n),ids=key,all=key))
        data=dict(GROVE_POSE=points,GROVE_SET=sets,GROVE_INVALID=[])
        old,new=g.poses(data.get,g.PREFIX,0)
        self.assertEqual((len(old),len(new)),(4563,0))
        for key,bad in (("GROVE_POSE",points[:-1]),("GROVE_SET",sets[:1]),("GROVE_INVALID",[{}]),
                        ("GROVE_POSE",points[:-1]+[dict(points[-1],id="1")])):
            with self.assertRaises(ValueError):
                g.poses(dict(data,**{key:bad}).get,g.PREFIX,0)

    def test_comparison(self):
        def run(i,active):
            stand,final,roots=g.registered(arm(active).get,active)
            return dict(old=[],new=[],stand=stand,final=final,roots=roots,groups=[],arm=1,back=i%2,
                        eyes=[],deep=[],plots=[],ready={},stops={})
        with patch.object(g,"read",side_effect=run):
            self.assertEqual(g.compare(range(4))["slope"]["stems"],"2")
        for field in ("old","new","eyes","deep","groups","roots","plots","ready","back","stops","final"):
            walks=[run(i,i>=2) for i in range(4)]
            walks[-1][field]="invalid"
            with patch.object(g,"read",side_effect=walks),self.assertRaises(ValueError):
                g.compare(range(4))


if __name__=="__main__":
    unittest.main()
