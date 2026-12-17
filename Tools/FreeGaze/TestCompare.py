"""Reject mismatched local diagnostics without requiring an engine."""
import io
import unittest
from Compare import session, check_capture


class SessionTests(unittest.TestCase):
    log = ('Capture started. CSV ID: ABC-53\nCSVEvent "Cmd: CsvProfile STOP" [Frame 11]\n'
           'LogCsvProfiler: Display: Frames : 12\n'
           'GENESIS_PIE PASS shore x_cm=5100.1 grounded=True captures=False frames=203\n')
    profile = ('EVENTS,FrameTime\n'+',16.7\n'*12+'EVENTS,FrameTime\n'
               '[HasHeaderRowAtEnd],1,[CSVID],abc-53,[csvmaxfilebytesreached],0,[commandline],-ShoreWalk\n')

    def test_complete(self):
        _, rows, _, command = check_capture(io.StringIO(self.profile), session(self.log))
        self.assertEqual((len(rows), command), (12, "-shorewalk"))

    def test_ambiguous_consumed_counter(self):
        for column in ("GazeCalls", "GameThreadTime", "GPUMem/LocalUsedMB", "DrawCall/Rock"):
            data = self.profile.replace("FrameTime", "FrameTime,"+column+","+column)
            if column.startswith("DrawCall/"):
                check_capture(io.StringIO(data), session(self.log))
            else:
                with self.assertRaises(ValueError):
                    check_capture(io.StringIO(data), session(self.log))

    def test_invalid_log(self):
        for bad in (self.log.replace("False", "True"), self.log.replace("11", "10"), self.log*2,
                    self.log.replace("Frames : 12", "Frames : 13"), self.log.replace("PASS", "FAIL")):
            with self.assertRaises(ValueError):
                session(bad)

    def test_incomplete_or_wrong_session(self):
        for bad in (self.profile.replace("abc-53", "abc-52"), self.profile.replace(",16.7\n", "", 1),
                    self.profile.replace("],0,", "],1,"), self.profile+"bad\n",
                    self.profile.replace("abc-53", "abc-53,[csvid],abc-53")):
            with self.assertRaises(ValueError):
                check_capture(io.StringIO(bad), session(self.log))


if __name__ == "__main__":
    unittest.main()
