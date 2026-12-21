"""Small synthetic masks; no engine or renderer."""
import base64
from pathlib import Path
import sys
import unittest
from unittest.mock import patch
import zlib
import numpy as np

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import CanopyDepth as cd


def packet(mask):
    buf=np.packbits(mask,bitorder="little").tobytes()
    parts=[dict(at=str(i),key="1",bits=base64.b64encode(buf[i:i+cd.STEP]).decode())
           for i in range(0,len(buf),cd.STEP)]
    return dict(key="1",bytes=str(len(buf)),hits=str(mask.sum()),crc=str(zlib.crc32(buf)),pitch="1664"),parts


S=dict(sight="0",source=(24,-48,.5357),c="0,0,1",u="0,1,0",v="-.5625,0,0",jitter="0,0")
SKY=np.zeros((cd.H,cd.W),bool)
ADULT=SKY.copy()
ADULT[:,:800]=True


def sample(visible):
    stamp,parts=packet(ADULT if visible else SKY)
    head=" ".join(f"{k}={v}" for k,v in stamp.items())
    lines=["UPLANDS digest=845b1ddb world=204","WILDWOOD_CANOPY parents=8922 snapshot=7a44f0a524e30890 ok=1",
           "-CanopyDepthFrames=1091 -CanopyDepth",
           f"RAD_CANOPY_STATE f=1091 station=Walk visible={int(visible)} groups=22 rows=8922",
           f"RAD_CANOPY f=1091 {head} sight=0 candidate=0 sim=45.5 dt=0.0416667 rect={cd.FRAME} "
           "eye=0,0,170 aim=90,0,0 jitter=0,0 c=0,0,1 u=0,1,0 v=-.5625,0,0",
           "MOTION_CLOTH f=1091 wx=600 wy=200 gust=0 wet=0",
           f"RAD_VIEW f=1091 key=1 cut=0 primary={cd.FRAME} output={cd.FRAME} secondary=1600,900 "
           "target=1600,900 aa=4 blur=0 fov=90 jitter=0,0"]
    for f in (1081,1105):
        lines.append(f"RAD_SUN f={f} pitch=-24 yaw=132 disk=.5357")
        for tag in ("SKY","CLOUD","FOG","FIELD"):
            lines.append(f"RAD_{tag} f={f} id=1 enabled=1")
    lines.extend(f"RAD_CANOPY_BITS f=1091 key=1 at={p['at']} bits={p['bits']}" for p in parts)
    return "\n".join(lines+["RAD_STOP pending=0","LogExit: Exiting"])


class Masks(unittest.TestCase):
    def test_mantle_requires_all_six_live_groups(self):
        marker="WOODLAND_MANTLE active=1 snapshot=7a44f0a524e30890 lists=6"
        trace=sample(True).replace("candidate=0","candidate=2")
        for receipt in ("",marker.replace("lists=6","lists=5"),marker.replace("active=1","active=0"),
                        marker.replace("7a44","ffff"),marker+"\n"+marker):
            with patch.object(Path,"read_text",return_value=receipt+"\n"+trace), self.assertRaises(ValueError):
                cd.read("trial",True,2)
        with patch.object(Path,"read_text",return_value=marker+"\n"+trace):
            self.assertIn(1091,cd.read("trial",True,2))
            for other in (0,1):
                with self.assertRaises(ValueError):
                    cd.read("trial",True,other)

    def test_slope_maple_is_independent_of_spruce(self):
        rows=["WOODLAND_SUGAR active=1 snapshot=7a44f0a524e30890 lists=1",
              "WILDWOOD_HILLSIDE mesh=SM_SugarLift_Vault count=955",
              "O11_CANOPY key=11202 code=202 mesh=SM_SugarLift_Vault parent=M_SunleafMaple "
              "n=955 read=955 pose=a419bd53 same=1 shadow=1 extent=295.8058,288.7279,620.2116 lo=35"]
        for i,shape in enumerate(("Pennon","Drape","Saddle")):
            rows.extend([f"WILDWOOD_CROWNS slot={i} mesh=SM_Canopy_{shape} count=1",
                         f"WILDWOOD_HILLSIDE mesh=SM_Canopy_{shape} count=1"])
        trace="\n".join(rows+[sample(True).replace("candidate=0","candidate=3")])
        with patch.object(Path,"read_text",return_value=trace):
            self.assertIn(1091,cd.read("maple",True,3))
        for old,new in (("SM_Canopy_","SM_Mantle_"),("11202","808"),("955","954"),
                        ("a419bd53","00000000"),("active=1","active=0"),("candidate=3","candidate=1")):
            with patch.object(Path,"read_text",return_value=trace.replace(old,new)), self.assertRaises((ValueError,RuntimeError)):
                cd.read("maple",True,3)

        tiers=("nanite=0 tiers=4 geometry=27564,26413,1,1.00000000|10427,8017,1,0.41999999|"
               "4202,2627,1,0.14500000|599,518,1,0.05500000")
        revised=(trace.replace("SUGAR","PALMATE").replace("SugarLift","Palmate")
                 .replace("candidate=3","candidate=4").replace("lo=35","lo=35 "+tiers))
        with patch.object(Path,"read_text",return_value=revised):
            self.assertIn(1091,cd.read("leaf",True,4))
            with self.assertRaises(RuntimeError):
                cd.read("leaf",True,3)
        for bad in (trace,revised.replace("295.8058","295.8059"),revised+"\n"+rows[0],revised+"\n"+rows[2],
                    revised.replace("8017","7561"),revised.replace("27564","27563"),
                    revised.replace("PALMATE","SUGAR"),revised.replace("candidate=4","candidate=3")):
            with patch.object(Path,"read_text",return_value=bad), self.assertRaises((ValueError,RuntimeError)):
                cd.read("leaf",True,4)

    def test_roundtrip(self):
        rng=np.random.default_rng(62712)
        a=rng.random(SKY.shape)>.63
        stamp,parts=packet(a)
        np.testing.assert_array_equal(a,cd.unpack(stamp,parts))
        for broken in (parts[1:],parts[:-1],parts+[parts[0]],parts[::-1]):
            with self.assertRaises(ValueError):
                cd.unpack(stamp,broken)
        for k in ("key","bytes","hits","pitch","crc"):
            with self.assertRaises(ValueError):
                cd.unpack(dict(stamp,**{k:"0"}),parts)

    def test_half(self):
        hidden=SKY.copy()
        hidden[:450,800:]=True
        r=cd.report(S,ADULT|hidden,hidden)
        self.assertAlmostEqual(r["main"]["sr"],.58869,places=3)
        self.assertAlmostEqual(r["main"]["adult"],.50)
        self.assertAlmostEqual(r["main"]["other"],.25)
        self.assertAlmostEqual(r["main"]["sky"],.25)
        self.assertIsNone(r["sun"])
        with self.assertRaises(ValueError):
            cd.report(S,SKY,hidden)

    def test_sight(self):
        sight=dict(S,sight="1",c="1,0,0",v="0,0,.5625",source=(0,0,.5357))
        r=cd.report(sight,ADULT,SKY)
        self.assertAlmostEqual(r["sun"]["adult"],.5)
        self.assertAlmostEqual(r["nearSun"]["sky"],.5)
        self.assertIsNone(cd.report(dict(sight,source=(24,-48,.5357)),SKY,SKY)["sun"])
        self.assertIsNone(cd.report(dict(sight,source=(0,44.81,.5357)),SKY,SKY)["sun"])
        with self.assertRaises(ValueError):
            cd.project(dict(sight,sight="0"))
        with self.assertRaises(ValueError):
            cd.project(dict(S,c="nan,0,1"))
        with self.assertRaises(ValueError):
            cd.project(dict(S,v="0,0,0"))
        cd.project(dict(S,c="-.000225,.0005,1",jitter="-.0005,-.0004"))

    def test_registration(self):
        samples=[sample(v) for v in (True,False)]
        with patch.object(Path,"read_text",side_effect=samples):
            on=cd.read("a",True,False)
            off=cd.read("b",False,False)
        self.assertAlmostEqual(cd.paired(on,off)[1091]["main"]["adult"],.5)
        for key in ("eye","jitter","sim","station","wx","u","source"):
            changed=dict(off[1091][0],**{key:"wrong"})
            with self.assertRaises(ValueError):
                cd.paired(on,{1091:(changed,SKY)})
        for a,b in (("visible=1","visible=0"),("candidate=0","candidate=1"),("groups=22","groups=0"),
                    ("primary=0,0,1600","primary=0,0,1336"),("dt=0.0416667","dt=.016"),
                    ("RAD_STOP","RAD_CANOPY_DROP reason=map\nRAD_STOP"),("RAD_SUN f=1081","RAD_SUN f=1080"),
                    ("hits=720000","hits=0"),("rows=8922","rows=8921"),("LogExit","Missing")):
            with patch.object(Path,"read_text",return_value=samples[0].replace(a,b)),self.assertRaises(ValueError):
                cd.read("a",True,False)

    def test_crossing_pose(self):
        fl=cd.crossing_route()
        events=["WOODLAND_SEATS total=8922 missing=0"]
        frames=[1133,1305,1463,1623,1784]
        for stop,f in enumerate(frames):
            events.extend((f"[{f%1000:3d}]LogTemp: Display: DEEP_VIEW stop={stop} view=1 xyz_cm=1,2,3 direction=88,90 fov=90",
                           f"RAD_CANOPY f={f} key=1 sight=1 candidate=0 eye=1.004,2,3 aim=88,90,0 c=1",
                           f"RAD_CANOPY_STATE f={f} station=Walk visible=1 groups=22 rows=8922"))
        log="\n".join(events)
        self.assertEqual(fl.upward_stops(log),frames)
        fl.check_upward(log,frames,False,False)
        for field,wrong in (("1.004","1.01"),("88,90,0","87,90,0"),("candidate=0","candidate=1"),
                            ("visible=1","visible=0"),("rows=8922","rows=8921"),("sight=1","sight=0")):
            with self.assertRaises(ValueError):
                fl.check_upward(log.replace(field,wrong,1),frames,False,False)
        with self.assertRaises(ValueError):
            fl.upward_stops(log.replace("view=1","view=2",1))

    def test_crown_clock(self):
        gain=1+(1-np.sqrt(40)/16)*(2-np.sqrt(40)/16)
        raw=dict(moving="11",driven="13",server="45.5",game="45.5",epoch="0",
                 wind=f"{6*gain},{2*gain},1,1",wet="0",fixed=".7,.5",
                 mids="|".join(["1,.8"]*11+["1,-1"]*2))
        stamp=dict(S,station="Walk",sim="45.5")
        cloth=dict(wx="600",wy="200",gust=".57")
        signature=cd.crown_clock(raw,stamp,cloth)
        a=dict(**stamp,**cloth,crown=signature)
        b=dict(a,gust=".59")
        pair=({1:(a,ADULT)},{1:(b,SKY)})
        self.assertEqual(list(cd.review([pair]))[0]["rejected"],["gust"])
        row=list(cd.review([pair],wind=True))[0]
        self.assertFalse(row["hemMatched"])
        self.assertAlmostEqual(row["stock"]["main"]["adult"],.5)
        b["crown"]=cd.crown_clock(dict(raw,fixed=".71,.5"),stamp,cloth)
        self.assertEqual(list(cd.review([pair],wind=True))[0]["rejected"],["crown"])
        for key,value in (("driven","12"),("moving","10"),("game","45.6"),("epoch",".1"),
                          ("mids","1,.8"),("fixed","1.1,.4"),("wind","6,2,1,1")):
            with self.assertRaises(ValueError):
                cd.crown_clock(dict(raw,**{key:value}),stamp,cloth)

    def test_frame_controls(self):
        ctrl=dict(S,station="Walk",gust="0")
        on={f:(ctrl,ADULT) for f in (1091,1341)}
        off={f:(ctrl,SKY) for f in on}
        changed=dict(off)
        changed[1341]=(dict(ctrl,gust="1"),SKY)
        result=list(cd.review([(on,off),(on,changed)]))
        self.assertEqual(result[1]["rejected"],["gust"])
        self.assertNotIn("stock",result[1])
        self.assertAlmostEqual(result[0]["trial"]["main"]["adult"],.5)
        with self.assertRaises(ValueError):
            cd.paired(on,changed)
        with self.assertRaises(ValueError):
            cd.archive([__file__,__file__])


if __name__=="__main__":
    unittest.main()
