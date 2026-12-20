from pathlib import Path
import sys
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/"Tools/Radiance"))
import Output as out


class OutputTest(unittest.TestCase):
    def test_neutral_reference(self):
        for n, code in [(0,0),(100,520),(203,594),(1000,769),(10000,1023)]:
            self.assertEqual(out.reference(n)["pq10"],code)
            self.assertAlmostEqual(out.decode(out.pq(n)),n,places=7)
        self.assertEqual(out.reference(80)["scRGB"],1.)
        self.assertEqual(out.reference(400)["scRGB"],5.)
        for n in (-1,10001,float("nan")):
            with self.assertRaises(ValueError):
                out.pq(n)
            with self.assertRaises(ValueError):
                out.decode(n)

    def test_require_consistent_signals(self):
        def state(window=1, target=1, fmt=3, gamut=2, pixel=18, size="1280,720"):
            return out.signature(dict(hdr=window,hdrTarget=target,format=fmt,gamut=gamut,target="1280,720"),
                                 dict(size=size,format=pixel))
        self.assertEqual(state(),"pq_engine")
        self.assertEqual(state(0,0,0,0,18),"sdr_engine")
        self.assertEqual(state(1,1,5,0,10),"scrgb_engine")
        self.assertEqual(state(target=0),"window_target_disagree")
        self.assertEqual(state(window=0,target=0),"flags_format_disagree")
        self.assertEqual(state(pixel=10),"unexpected_gamut_or_buffer")
        self.assertEqual(state(gamut=0),"unexpected_gamut_or_buffer")
        self.assertEqual(state(fmt=7),"linear_capture")
        self.assertEqual(state(size="2560,1600"),"size_mismatch")
        self.assertEqual(state(fmt=-1),"unknown")

    def test_switch_and_hole(self):
        view = "RAD_VIEW f={} key=2 target=1280,720 hdr=0 hdrTarget=0 format=0 gamut=0"
        buffer = "RAD_BUFFER f={} size=1280,720 format=18"
        lines = [view.format(i) for i in (1,2,4,5)] + [buffer.format(i) for i in (1,2,4)]
        result = out.report(lines,1,6)
        self.assertEqual(result["counts"],{"sdr_engine":3,"missing_buffer":1})
        self.assertEqual(result["missing_views"],2)
        self.assertEqual([x["start"] for x in result["spans"]],[1,4,5])
        self.assertFalse(result["signal_verified"] or result["panel_verified"])
        with self.assertRaises(ValueError):
            out.report(lines+[view.format(2).replace("key=2","key=3")],1,6)

    def test_requested_hdr_but_sdr_engine(self):
        meta = ("RAD_DISPLAY f=1 requested=1 configPeak=0 overridePeak=0 minNits=0 maxNits=100 "
                "fullNits=100 whiteNits=203 whiteMode=0 uiMode=0 uiNits=203 uiLevel=1 aces=2")
        data = ["RAD_VIEW f=1 key=1 target=1280,720 hdr=0 hdrTarget=0 format=0 gamut=0",
                "RAD_BUFFER f=1 size=1280,720 format=18",meta]
        result = out.report(data,1,1)
        self.assertEqual(result["requests_without_hdr"],1)
        self.assertEqual(result["spans"][0]["engine_metadata"]["whiteNits"],203)
        for bad in (data+[meta],data[:-1]+[meta.split(" uiLevel")[0]],data[:-1]+[meta.replace("203","nan")]):
            with self.assertRaises(ValueError):
                out.report(bad,1,1)


if __name__ == "__main__":
    unittest.main()
