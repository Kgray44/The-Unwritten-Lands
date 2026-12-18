"""Exercise the production route generator and evidence boundaries without running UE."""
import argparse
import math
import subprocess
from pathlib import Path
import unittest

from . import PlayEvidence as E, PlayPlan as P, PlayRoute as R, WorldWork, PlayPair


class PlayTests(unittest.TestCase):
    def test_world_observer(self):
        root = Path(__file__).resolve().parents[3]
        proposed = WorldWork.proposal(root)
        self.assertEqual(proposed.count("CSV_SCOPED_TIMING_STAT(ULWorld,"), len(WorldWork.TAGS))
        self.assertEqual(proposed.count("CSV_DEFINE_CATEGORY(ULWorld,false)"), 1)
        self.assertEqual(len(set(WorldWork.TAGS)), len(WorldWork.TAGS))
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"],
                       input=proposed.encode("utf-8"), cwd=root, check=True)
        for name in WorldWork.FUNCTIONS:
            code = (root/"Source/UnwrittenLands"/name).read_text(encoding="utf-8")
            patched = WorldWork.weave(name, code)
            with self.assertRaises(ValueError):
                WorldWork.weave(name, patched)
            # The original expressions, order and conditions must survive.
            def tokens(source):
                return [line.strip() for line in source.splitlines() if line.strip() not in ("{", "}")
                        and "ULWorld" not in line and "ProfilingDebugging/CsvProfiler.h" not in line]
            self.assertEqual(tokens(code), tokens(patched))

    def test_picture_integrity(self):
        import struct
        import zlib
        from . import PlayPictures as V
        def chunk(kind, data):
            return struct.pack(">I",len(data))+kind+data+struct.pack(">I",zlib.crc32(kind+data))
        png = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">II",2560,1600)+bytes(5)) +
               chunk(b"IDAT",b"fixture") + chunk(b"IEND",b""))
        self.assertEqual(len(V.png(png)), 64)
        for bad in (png[:-1], png+b"extra", png.replace(b"fixture",b"f1xture"), png[8:]):
            with self.assertRaises(ValueError):
                V.png(bad)
        a = argparse.Namespace(route="creek", pictures=True, policy="normal", reel=True,
                               preinit=False, trace=False)
        _, events, params = R.command(a, "test", "log")
        self.assertEqual([i for i,c in events if c=="Shot"], list(range(250,310)))
        self.assertIn("-fps=30", params)
        a.pictures = False
        with self.assertRaises(ValueError):
            R.command(a, "test", "log")

    def test_exact_pair(self):
        vals = dict.fromkeys(("n", "elapsed_s", "mean_ms", "engine_hz", "median", "p95", "p99",
                             "p999", "maximum", "low_1pct_hz", "low_0_1pct_hz", "over_33_3_ms",
                             "over_50_ms"), 1)
        active = dict(pacing=vals, counters={})
        data = dict(route="loop", checks={"issues":[]}, profile={}, ac=True, policy="normal",
                    controls={"r.TSR.AsyncCompute": "2"}, source_sha="base", capture_id="a", trace_sha="x",
                    timing=dict(**active, active=active, boot_capture=False),
                    eye=[(0, 0, 0, 1, 0, 0, 0, 0, 1)])
        trial = dict(data, policy="async-tsr", controls={"r.TSR.AsyncCompute":"3"},
                     capture_id="b", trace_sha="y")
        self.assertEqual(PlayPair.compare(data, trial)["metrics"]["active"]["mean_ms"]["delta"], 0)
        for delta in (dict(controls=data["controls"]), dict(source_sha="new"), dict(ac=None),
                      dict(trace_sha="x"), dict(profile={"device":"other"}), dict(route="finder"),
                      dict(eye=[(1, 0, 0, 1, 0, 0, 0, 0, 1)])):
            with self.assertRaises(ValueError):
                PlayPair.compare(data, trial | delta)

    def test_capture_modes(self):
        self.assertEqual(len(P.FACES_BY_KEY), 5)
        for route in P.ROUTES:
            for images in (False, True):
                a = argparse.Namespace(route=route, pictures=images, policy="normal",
                                       preinit=False, trace=False)
                if route == "weather" and not images:
                    with self.assertRaises(ValueError):
                        R.command(a, "test", "log")
                    continue
                frames, actions, params = R.command(a, Path("Tests/Test"), Path("Evidence/Test.log"))
                self.assertTrue(all(0 < i < frames-2 for i, _ in actions))
                self.assertEqual(actions, sorted(actions, key=lambda item: item[0]))
                self.assertTrue(len(" ".join(params)) < 16000)
                self.assertEqual("Shot" in [c for i,c in actions], images or route == "geometry")
                self.assertEqual(any("LeftMouseButton" in c for i,c in actions),
                                 images and route == "finder")
                self.assertIn("-RenderOffscreen", params)
                self.assertNotIn("-FiveFaces", params)
                self.assertEqual("-FaceControls" in params, route in P.FACES_BY_KEY or route == "weather")
                self.assertNotIn("-MeadowStock", params)
                self.assertNotIn("-ExitAfterCsvProfiling", params)
                self.assertTrue(any("quit" in s for s in params))
        self.assertNotIn("-benchmark", P.plan("boot")[2])
        self.assertIn("-benchmark", P.plan("loop")[2])

    def test_distinct_trials(self):
        for policy, change in (("async-tsr", "r.TSR.AsyncCompute 3"),
                               ("async-shadow", "r.Shadow.Virtual.AsyncProjection 1"),
                               ("pool4", "-ForceDPCVars=r.pso.PrecompileThreadPoolSizeMax=4"),
                               ("stock", "-MeadowStock")):
            a = argparse.Namespace(route="loop", pictures=False, policy=policy, preinit=False, trace=False)
            _, _, params = R.command(a, "folder", "log")
            args = " ".join(params)
            self.assertIn(change, args)
            self.assertIn("r.ScreenPercentage 100,", args)
            self.assertIn("r.VSync 0", args)
            self.assertIn("t.MaxFPS 0", args)
        a.trace = True
        with self.assertRaises(ValueError):
            R.command(a, "folder", "log")
        a.policy = "normal"
        n, actions, params = R.command(a, "folder", "log")
        self.assertEqual(n, 300)
        self.assertEqual(actions, [(f,c) for f,c in P.plan("loop")[1] if f < 298])
        self.assertIn("-trace=cpu,frame,bookmark", params)

    def test_output_mute_keeps_mixer(self):
        a = argparse.Namespace(route="creek", preinit=False, trace=False, policy="normal",
                               pictures=False, mix=True)
        command = R.command(a, "folder", "log")[2]
        for word in ("-CoastAudio","-MuteAudio","-UseFixedTimeStep","-fps=30"):
            self.assertIn(word, command)
        for word in ("-NoSound","-benchmark"):
            self.assertNotIn(word, command)
        a.policy = "dynamic-hzb"
        with self.assertRaises(ValueError):
            R.command(a, "folder", "log")
        a.detail, a.mix = True,False
        self.assertIn("r.Shadow.Virtual.DynamicHZB 1", " ".join(R.command(a, "folder", "log")[2]))

    def test_cloak_run(self):
        path = [(i*12,0,0,1,0,0,0,0,1) for i in range(610)]
        first = "[ 48]LogTemp: Display: GENESIS_VIEW first=1 pawn=walker\n"
        third = "[534]LogTemp: Display: GENESIS_VIEW first=0 pawn=walker"
        self.assertEqual(E.route_checks("cloak",path,first+third)["issues"], [])
        for text in (first, third, first+third.replace("534","420"), first+third+"\nGENESIS_FACE selected=3"):
            self.assertTrue(E.route_checks("cloak",path,text)["issues"])
        self.assertTrue(E.route_checks("cloak",[path[0]]*610,first+third)["issues"])

    def test_climate_sequence(self):
        path = [(0, 0, 0, 1, 0, 0, 0, 0, 1)]*1300
        lines = []
        for i, (at, key) in enumerate(P.WEATHER):
            for kind, offset in (("selected",4), ("settled",221)):
                lines.append(f"[{(at+offset)%1000}]LogTemp: Display: GENESIS_FACE {kind}={i} air=1")
        self.assertFalse(E.route_checks("weather", path, "\n".join(lines))["issues"])
        self.assertTrue(E.route_checks("weather", path, "\n".join(lines[:-1]))["issues"])
        lines[-1] = lines[-1].replace("settled=4","settled=3")
        self.assertTrue(E.route_checks("weather", path, "\n".join(lines))["issues"])

    def test_soil_isolated(self):
        from . import PlayGround as G
        args = argparse.Namespace(route="boot", preinit=False, trace=False, policy="normal", slot=95,
                                  pictures=False, probe="verify-reuse")
        s = " ".join(R.command(args, "folder", "log")[2])
        self.assertIn("-GroundVerify -IslandReuseShore", s)
        for side in (dict(pictures=True), dict(route="loop"), dict(policy="pool4"), dict(slot=94)):
            with self.assertRaises(ValueError):
                R.command(argparse.Namespace(**(vars(args) | side)), "folder", "log")
        marker = "GENESIS_REUSE_SHORE version=7 vertices=66049\n"
        check = f"GENESIS_GROUND_CHECK stage=1 ground={'AB'*20} sea={'CD'*20} body=3"
        self.assertEqual(G.parse(marker+check, "verify-reuse"), G.parse(check, "verify"))
        for text in (check, marker*2+check, marker+check.replace("3","1"),
                     marker+check.replace("CD","AB"), marker+check+"\n"+check):
            with self.assertRaises(ValueError):
                G.parse(text, "verify-reuse")
        cost = ("GENESIS_GROUND_COST stage=1 hash_ms=0.0100 register_ms=0.0150 section_ms=410.0000 "
                "soil_ms=0.0200 body_registered=1 body_section=3 bytes_section=128 bytes_ocean=256 "
                "bytes_populate=64 scope_ms=703.2000")
        self.assertEqual(G.parse(cost, "cost")["section_ms"], 410.)
        for text in (cost.replace("body_section=3","body_section=0"), cost.replace("128","0"),
                     check, marker+cost, cost+"\n"+check):
            with self.assertRaises(ValueError):
                G.parse(text, "cost")

    def test_release(self):
        lease = dict(owner="optimization", job="PlayRun", outcome="released", code=0,
                     childCode=0, started=8, finished=15, contended=False)
        record = dict(args=dict(label="Run"), started=9, exit=0, yielded=False, clean=True)
        E.check_lease(lease, record)
        for change in (dict(owner="core"), dict(job="PlayOther"), dict(outcome="running"),
                       dict(contended=True), dict(started=14), dict(childCode=1), dict(code=75)):
            with self.assertRaises(ValueError):
                E.check_lease(lease | change, record)
        for change in (dict(clean=False), dict(exit=777003), dict(yielded=True)):
            with self.assertRaises(ValueError):
                E.check_lease(lease, record | change)

    def test_loop_needs_actual_turn_and_return(self):
        def path(arc, back):
            for n in range(1100):
                x = max(0, min(n-300, 280)) - max(0, min(n-690, 280)) * back
                yaw = math.radians(min(max(n-200, 0), 60)*arc + min(max(n-616, 0), 30)*6)
                yield x*12, 2, 3, math.cos(yaw), math.sin(yaw), 0, 0, 0, 1
        self.assertFalse(E.route_checks("loop", list(path(6, 1)), "")["issues"])
        self.assertIn("rotation", E.route_checks("loop", list(path(0, 1)), "")["issues"])
        self.assertIn("return", E.route_checks("loop", list(path(6, 0)), "")["issues"])

    def test_settlement(self):
        path = [(0, 0, 0, 1, 0, 0, 0, 0, 1)] * 490
        for number, key in enumerate(P.FACES_BY_KEY):
            body = f"GENESIS_FACE selected={number} from=0\n[399]LogTemp: Display: GENESIS_FACE settled={number} air=5"
            self.assertFalse(E.route_checks(key, path, body)["issues"])
            for bad in (body.replace("399", "422"), body.replace("selected", "missing"),
                        body.replace("settled", "waiting")):
                self.assertTrue(E.route_checks(key, path, bad)["issues"])

    def test_no_claim_from_command(self):
        path = [(0, 0, 0, 1, 0, 0, 0, 0, 1)] * 360
        checks = E.route_checks("boot", path, "Input.+key W")
        self.assertIn("no sustained movement", checks["issues"])
        self.assertIn("perspective pair", checks["issues"])
        path[-1] = (math.nan, 0, 0, 1, 0, 0, 0, 0, 1)
        with self.assertRaises(ValueError):
            E.route_checks("boot", path, "")
