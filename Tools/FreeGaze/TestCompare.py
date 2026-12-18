"""Reject mismatched local diagnostics without requiring an engine."""
import io
import unittest
from unittest.mock import Mock
from Compare import session, check_capture, check_log, resolve_work, measure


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


    def test_scope_gap(self):
        from Compare import check_game_scopes
        cols = ["FrameTime", "GameThreadTime", "GameThread/WandererPose", "GameThread/StreamFoam"]
        check_game_scopes(cols, [["16", "10", "0", ".01"],["16", "10", ".07"]])
        for row in (["16", "10"], ["16", "10", "0",""], ["16", "10", "0","0"]):
            with self.assertRaisesRegex(ValueError,"Empty game-thread"):
                check_game_scopes(cols,[["16", "10", ".05"],row])

    def test_paired_capture_separates_scopes(self):
        def capture_for(trial, mutate=lambda x:x):
            counters = "GameThread/WandererPose,WandererFingers,WandererSoles,WandererHair,WandererCloth"
            values = ".08,.03,.02,.04,.06"
            command = "-GazeTempo -csvGpuStats -csvCategories=GPUMem"
            if trial:
                counters += ",GazeCalls,GazeResolve,GazeSweep,GazePresentation,GazeSweeps"
                values += ",1,.11,.03,.02,1"
                command += " -FreeGaze"
            ident = "bb" if trial else "aa"
            header = "EVENTS,FrameTime,"+counters+"\n"
            body = header+(",16.7,"+values+"\n")*12+header
            body += f"[HasHeaderRowAtEnd],1,[CSVID],{ident},[csvmaxfilebytesreached],0,[commandline],{command}\n"
            profile = Mock()
            profile.open.return_value = io.StringIO(mutate(body))
            return measure(profile,trial,(ident,12),tempo=True)
        base, plain = capture_for(False)
        context, trial = capture_for(True)
        self.assertEqual(base,context)
        warm,_ = capture_for(True,lambda text:text.replace("-GazeTempo","-GazeTempo -GazeSettle"))
        self.assertNotEqual(base,warm)
        with self.assertRaisesRegex(ValueError,"Empty game-thread"):
            capture_for(False,lambda text:text.replace(",.08,",",0,"))
        self.assertEqual(trial["local_counters"]["WandererFingers"]["mean"],.03)
        self.assertEqual(plain["local_counters"]["WandererSoles"]["mean"],.02)
        self.assertAlmostEqual(trial["resolve_excluding_sweep_and_presentation_ms"]["mean"],.06)
        self.assertNotIn("resolve_excluding_sweep_and_presentation_ms",plain)
        for edit in (lambda s:s.replace("1,.11","2,.11"),
                     lambda s:s.replace(".03,.02,1",".03,-.02,1"),
                     lambda s:s+"trailer\n", lambda s:s+" -benchmark",
                     lambda s:s.replace(" -FreeGaze","")):
            with self.assertRaises(ValueError):
                capture_for(True,edit)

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
