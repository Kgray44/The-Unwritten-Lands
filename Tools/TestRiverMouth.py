from pathlib import Path
import unittest

from RiverMouth import foam


class TestRiverMouth(unittest.TestCase):
    def test_local_foam(self):
        marker="float foam = saturate(FoamStrength*(shoreFoam + offshoreFoam));"
        source="float shoreFoam=1.;\n"+marker+"\nreturn foam;"
        old=foam(source,False)
        new=foam(source)
        before,after=new.split("    float shearMask=")
        added,tail=after.split("}\n"+marker)
        self.assertIn("RiverJet.b>0.",before)
        self.assertIn("jet)*closeDetail",added)
        self.assertNotIn("fwidth",added)
        self.assertNotIn("offshoreFoam",added)
        self.assertEqual(before.rstrip()+"\n}\n"+marker+tail,old)

    def test_native_inputs(self):
        # Inspect the existing uncompressed custom node on the UE 5.9
        # parent. The editor remains the only writer of binary assets.
        path=Path(__file__).resolve().parents[1]/"Content/UnwrittenLands/Environment/M_Lace.uasset"
        data=path.read_bytes()
        if data.startswith(b"version https://git-lfs"):
            self.skipTest("Need the hydrated UE material")
        pivot=data.index(b"float foam = saturate(FoamStrength*")
        raw=data[data.rindex(b"\0",0,pivot)+1:data.index(b"\0",pivot)]
        source=raw.decode().replace("\r","")
        for name in ("whiteEdge","wfShiver","patches","closeDetail"):
            self.assertIn(name,source)
        for name in ("shearMask","jetWhite","streakField","float gaps="):
            self.assertNotIn(name,source)
        generated=foam(source)
        self.assertEqual(generated.count("float jetWhite="),1)
        dest=path.with_name("M_RiverSurf.uasset").read_bytes()
        if dest.startswith(b"version https://git-lfs"):
            self.skipTest("Need the hydrated outlet material")
        self.assertEqual(dest.replace(b"\r",b"").count(generated.encode()),1)
