"""Reject mismatched local diagnostics without requiring an engine."""
import io
import unittest
from unittest.mock import Mock
from Compare import session, check_capture, check_log, resolve_work


class SessionTests(unittest.TestCase):
    log = ('Capture started. CSV ID: ABC-53\nCSVEvent "Cmd: CsvProfile STOP" [Frame 11]\n'
           'LogCsvProfiler: Display: Frames : 12\n'
           'GENESIS_PIE PASS shore x_cm=5100.1 grounded=True captures=False frames=203\n')
    profile = ('EVENTS,FrameTime\n'+',16.7\n'*12+'EVENTS,FrameTime\n'
               '[HasHeaderRowAtEnd],1,[CSVID],abc-53,[csvmaxfilebytesreached],0,[commandline],-ShoreWalk\n')

    def test_complete(self):
        _, rows, _, command = check_capture(io.StringIO(self.profile), session(self.log))
        self.assertEqual((len(rows), command), (12, "-shorewalk"))

    def test_camera_scope_accounting(self):
        h = ["GazeResolve","GazeSweep","GazeCalls","GazePresentation"]
        self.assertAlmostEqual(resolve_work(h,[[".1",".03","1",".02"],[".1",".01","1"]])["mean"],.07)
        self.assertIsNone(resolve_work(h,[[".01",".05","1"]]))
        self.assertEqual(resolve_work(h,[[".1",".101","1"]])["mean"],0.)
        for count in ("2", "0", ""):
            with self.assertRaises(ValueError):
                resolve_work(h,[[".1",".02",count]])

    def test_ambiguous_consumed_counter(self):
        for column in ("GazeCalls", "GameThreadTime", "GPUMem/LocalUsedMB", "DrawCall/Rock"):
            data = self.profile.replace("FrameTime", "FrameTime,"+column+","+column)
            if column.startswith("DrawCall/"):
                check_capture(io.StringIO(data), session(self.log))
            else:
                with self.assertRaises(ValueError):
                    check_capture(io.StringIO(data), session(self.log))

    def test_tempo_is_distinct(self):
        log = Mock()
        tempo = (self.log.split("GENESIS_PIE")[0]+"GENESIS_ISLAND digest=84252641\n"
                 +"GAZE_PROFILE trial=0 defaults=1\n"
                 +"GAZE_TEMPO viewport=800x600 tuning=(90,0)\n"*2
                 +"GAZE_TEMPO PASS x_cm=3000.0 y_cm=450.5 peak_vx=760.0 walk=380.0 strafe=380.0 switches=8 close=4 yaw=15\n")
        log.read_text.return_value = tempo
        self.assertEqual(check_log(log, False, True)[1], (3000.,450.5))
        with self.assertRaises(ValueError):
            session(tempo)
        with self.assertRaises(ValueError):
            session(self.log, True)
        for bad in (tempo.replace("trial=0","trial=1"), tempo.replace("defaults=1","defaults=0"),
                    tempo+"GAZE_PROFILE trial=0 defaults=1", tempo.replace("GAZE_PROFILE","OTHER"),
                    tempo.replace("close=4","close=3"), tempo.replace("800","801",1),
                    tempo+"Tracing Screenshot", tempo+"-FreeGaze", tempo.replace("760.0","380.0")):
            log.read_text.return_value = bad
            with self.assertRaises(ValueError):
                check_log(log, False, True)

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
