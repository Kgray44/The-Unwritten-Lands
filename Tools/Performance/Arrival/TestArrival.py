"""python -B -m unittest Tools.Performance.Arrival.TestArrival"""
import json
from pathlib import Path
import tempfile
import unittest

from .Replay import MAP, Deferred, audit, scan


def line(ms, message):
    return f"[2026.12.17-13.03.{ms//1000:02}:{ms%1000:03}][  3]{message}"


def capture(menu=False):
    yield "LogInit: ExecutableName: " + ("UnrealEditor.exe" if menu else "UnwrittenLands.exe")
    yield "LogInit: Build Configuration: Development"
    yield "LogInit: Engine Version: 5.9.0-61469031"
    flags = "-game -WayfinderProfile" if menu else '-benchmark -ExecCmds="Input.+key W"'
    yield f"LogInit: Command Line: -RenderOffscreen -Private=REDACT {flags}"
    yield line(0, "LogLoad: LoadMap: " + MAP)
    yield line(1, "LogRHI: Could not open FPipelineCacheFile: REDACT.stable.upipelinecache")
    yield line(1, "LogD3D12RHI: Not using pipeline state disk cache per r.D3D12.PSO.DiskCache=0")
    yield line(2, "LogTemp: Display: GENESIS_CREEK length_m=219 vertices=123 ms=12.25")
    yield line(10, "LogTemp: Display: GENESIS_GROVE SM_FirNanite count=7342 placement_ms=9 register_ms=78")
    yield line(200, "LogTemp: Display: GENESIS_ISLAND digest=65c76b9b vertices=66049 sample_ms=48 collision_ms=55 total_ms=192")
    yield line(225, "LogTemp: Display: GENESIS_EXPLORER installed pawn=BP_ThirdPersonCharacter_C_12 role=3")
    yield line(260, "LogLoad: Took 0.260 seconds to LoadMap(" + MAP + ")")
    yield line(300, "LogLoad: (Engine Initialization) Total time: 3.71 seconds")
    if menu:
        yield line(4400, "LogTemp: Display: WAYFINDER transition=0 ms=0.01")
    else:
        for i in range(2):
            yield line(400+i, "LogRHI: Display: Encountered a new graphics PSO: 12345678 (PSOPrecacheState: Missed)")
        for ms in (100, 200, 400):
            yield line(460+ms, f"LogD3D12RHI: Waited for PSO creation for {ms}.000000ms")
        for total in (50, 100):
            yield line(900+total, f"LogPSOHitching: Encountered {total} PSO creation hitches so far "
                                  f"(10 graphics, {total-9} compute). 0 of them were precached.")
        for i in range(40):
            yield line(1200+i*20, "LogCharacterMovement: VeryVerbose: [Role:3] FindFloor: "
                       f"BP_ThirdPersonCharacter_C_12 at location X={i*6} Y=0 Z=963")
    yield line(6000, "LogCore: Engine exit requested")
    yield line(6010, "LogCore: Engine exit requested")
    yield line(6460, "LogD3D12RHI: Waited for PSO creation for 200.000000ms")
    yield line(7500, "LogExit: Exiting.")
    yield line(7501, "Log file closed, ...")


class TestArrival(unittest.TestCase):
    def test_nested_island_and_recurring_hashes(self):
        with tempfile.TemporaryDirectory() as directory:
            log = Path(directory) / "synthetic.log"
            log.write_text("\n".join(capture()), encoding="utf-8")
            replay = audit(log, log)
        self.assertEqual(replay["island"]["generated"][0]["count"], 7342)
        self.assertEqual(replay["island"]["sample_ms"], 48)
        self.assertEqual(replay["creek_inside_sample_ms"], 12.25)
        self.assertEqual(replay["repeated_miss_hashes_before_exit"]["graphics"], 1)
        self.assertEqual(replay["pso"]["new_pso_messages"]["graphics/Missed"], 2)
        for private in ("REDACT", "12345678", "BP_ThirdPersonCharacter", "65c76b9b"):
            self.assertNotIn(private, json.dumps(replay))

    def test_movement_is_only_a_probe(self):
        replay, _ = scan(capture())
        self.assertEqual(replay["init_to_first_forward_probe_ms"], 920)
        self.assertEqual(replay["shutdown_ms"], 1500)
        self.assertEqual(replay["island_to_character_ms"], 25)
        self.assertIsNone(replay["control_ms"])
        self.assertIsNone(replay["cache_state"])
        self.assertEqual(replay["pso"]["disabled_d3d12_caches"], ["DiskCache"])
        self.assertEqual(replay["qualification"], "NOT RUN")

    def test_thresholds_are_not_durations_or_frame_counts(self):
        pso = scan(capture())[0]["pso"]
        self.assertEqual(pso["skewed_splits"], 2)
        self.assertEqual(pso["runtime_creation_milestones"]["before_probe_motion"]["at_least"], 100)
        self.assertEqual(pso["max_logged_wait_threshold_ms"], {"before_probe_motion": 400, "shutdown": 200})

    def test_exit_request_on_last_tick(self):
        events = list(capture())
        events.insert(-4, next(s for s in reversed(events) if "X=234 " in s).replace("01:980", "06:000"))
        self.assertEqual(scan(events)[0]["floor_probes"], 40)
        events[-5] = events[-5].replace("06:000", "06:001")
        self.assertEqual(scan(events)[0]["final_tick_probe"], {"dx_cm": 234., "after_request_ms": 1.})
        events[-5] = events[-5].replace("[  3]", "[  4]")
        with self.assertRaises(ValueError):
            scan(events)

    def test_shutdown_cannot_complete_motion(self):
        events = list(capture())
        last = next(s for s in reversed(events) if "X=234 " in s)
        events.insert(-4, last.replace("01:980", "06:001"))
        events.insert(-4, last.replace("01:980", "06:002"))
        with self.assertRaisesRegex(ValueError, "shutdown floor probe"):
            scan(events)
        events.pop(-5)
        events[events.index(last)] = last.replace("X=234", "X=140")
        with self.assertRaisesRegex(ValueError, "Incomplete forward movement"):
            scan(events)

    def test_shutdown_intervals_are_bounded_by_markers(self):
        events = list(capture())
        self.assertIsNone(scan(events)[0]["shutdown_log_intervals"])
        events.insert(-3, line(6020, "LogSlate: Slate User Destroyed."))
        events.insert(-2, line(7000, "LogExit: Preparing to exit."))
        events.insert(-2, line(7050, "LogD3D12RHI: Waited for PSO creation for 100.000000ms"))
        data = scan(events)[0]["shutdown_log_intervals"]
        self.assertEqual(data, dict(request_to_slate_ms=20, slate_to_pre_exit_ms=980,
                                    slate_to_first_pso_warning_ms=440, pso_warning_messages=1,
                                    pre_exit_to_log_exit_ms=500))
        without_warning = [s for s in events if "Waited for" not in s]
        gap = scan(without_warning)[0]["shutdown_log_intervals"]
        self.assertIsNone(gap["slate_to_first_pso_warning_ms"])
        self.assertEqual(gap["pso_warning_messages"], 0)
        events.insert(-5, line(6030, "LogSlate: Slate User Destroyed."))
        self.assertIsNone(scan(events)[0]["shutdown_log_intervals"])

    def test_missing_counters_not_zero(self):
        replay, _ = scan(capture(menu=True))
        self.assertIsNone(replay["pso"]["new_pso_messages"])
        self.assertIsNone(replay["pso"]["runtime_creation_milestones"])
        self.assertIsNone(replay["init_to_first_forward_probe_ms"])
        self.assertEqual(replay["init_to_menu_probe_ms"], 4100)

    def test_reject_partial_wrong_and_contaminated_runs(self):
        for old, new in (("Log file closed", "cut"), ("-benchmark", "-ShadowShots"),
                         ("X=234", "X=4"), ("Z=963", "Z=-1"), ("GENESIS_ISLAND", "other"),
                         ("LogExit: Exiting.", "Fatal error:"), ("3.71", "NaN"),
                         ("13.03.00:225", "13.03.00:115"), ("UnwrittenLands.exe", "UnrealEditor.exe")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                scan(s.replace(old, new) for s in capture())

    def test_exclude_instrumented_builds(self):
        for mark in ("-GroundImmediate", "-ArrivalControl", "GENESIS_GROUND_CHECK", "GENESIS_ARRIVAL"):
            with self.subTest(mark=mark), self.assertRaises(ValueError):
                scan(s.replace("-benchmark", "-benchmark "+mark) if mark.startswith("-")
                     else s.replace("GENESIS_ISLAND", mark+" GENESIS_ISLAND") for s in capture())

    def test_yield(self):
        with self.assertRaises(Deferred):
            scan(["GENESIS_REVIEW YIELD"])
