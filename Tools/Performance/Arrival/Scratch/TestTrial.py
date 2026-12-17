"""Only small private fixtures. Never launch Unreal or apply a diff to Core."""
import subprocess
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from . import Trial as trial
from ...Ground.Archive import Ground, Staging
from ...Ground.Archive.TestStaging import fingerprint


def run(arm, day, mode="audit"):
    sample = fingerprint(1, mode, day)
    normals = 0 if arm in ("normals", "both") else 1948608
    points = 0 if arm in ("points", "both") else 1585176
    sample = sample.replace("-unattended", "-unattended -Arrival"+arm.title())
    sample = sample.replace("bytes_ocean=200", f"bytes_ocean={10091304+normals}")
    sample = sample.replace("bytes_populate=60", "bytes_populate=1585176")
    rows = []
    for line in sample.splitlines():
        rows.append(line)
        if "GENESIS_GROUND_" in line:
            rows.append(line.split("GENESIS_")[0]+f"GENESIS_ARRIVAL arm={Ground.ARMS[arm]} ocean=81192 "
                        f"normal_bytes={normals} before_points=1585176 after_points={points}")
    return "\n".join(rows)+"\n"


def analyze(arm, day, mode="audit"):
    return Ground.parse(run(arm, day, mode), current=True, bed=True, mode=mode, scratch=arm)


class TrialTests(unittest.TestCase):
    def test_three_experiments(self):
        for arm in ("normals", "points", "both"):
            compare = [analyze("control", 1, "verify"), analyze(arm, 2, "verify")]
            costs = [analyze("control", 4), analyze(arm, 3)]
            report = Staging.compare(compare, costs, scratch=arm)
            self.assertEqual(report["chronological_order"], [arm, "control"])
            for world in report["worlds"].values():
                for field, size, skip in (("normal_bytes", 1948608, "points"), ("after_points", 1585176, "normals")):
                    self.assertEqual(world["scratch_bytes"][field]["median_change"], 0 if arm == skip else -size)
            with self.assertRaises(ValueError):
                Staging.compare(compare, costs)

    def test_reject_false_or_missing_release(self):
        text = run("both", 1)
        for a, b in (("arm=4", "arm=3"), ("normal_bytes=0", "normal_bytes=1948608"),
                     ("after_points=0", "after_points=1585176"), ("ARRIVAL", "OTHER"),
                     ("-ArrivalBoth", "-ArrivalBoth -ArrivalControl"), ("-ArrivalBoth", "-ArrivalBoth=0"),
                     ("-ArrivalBoth", "-ArrivalBoth -GroundImmediate"), ("before_points=1585176", "before_points=1599999"),
                     ("ocean=81192", "ocean=81191"), ("-ArrivalBoth", "")):
            self.assertIn(a, text)
            with self.subTest(a=a), self.assertRaises(ValueError):
                Ground.parse(text.replace(a, b, 1), current=True, bed=True, mode="audit", scratch="both")
        with self.assertRaises(ValueError):
            Ground.parse(text, current=True, bed=True, mode="audit")

    def test_engine_and_project_pins(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            for name in trial.ENGINE:
                src = root/name
                src.parent.mkdir(parents=True, exist_ok=True)
                src.write_text("unreviewed")
            with self.assertRaises(ValueError):
                trial.check_engine(root)
            for name in trial.PINS:
                src = root/name
                src.parent.mkdir(parents=True, exist_ok=True)
                src.write_bytes((trial.ROOT/name).read_bytes())
            with patch.object(trial, "check_engine") as check:
                diff = trial.generate(root, root)
                check.assert_called_once_with(root)
                self.assertIn("--- /dev/null", diff)
                subprocess.run(["git", "apply", "--check", "-"], input=diff.encode(), cwd=root, check=True)
                (root/trial.ISLAND).write_text("newer version")
                with self.assertRaises(ValueError):
                    trial.generate(root, root)

    def test_lifetimes(self):
        original = trial.read_sources(trial.ROOT)
        code = trial.change(original)
        if "Outflow.WithRunoff(LastWetness)" in original:
            marker = "void AIsland::ApplyWeather("
            self.assertEqual(code[code.index(marker):], original[original.index(marker):])
            self.assertEqual(code.count('SetVectorParameterValue(TEXT("RiverJet"),Jet)'), 2)
        markers = ["FArrivalAudit Arrival;", "FGroundProbe Probe;", "GroundMesh->CreateMeshSection_LinearColor",
                   "Normals.Empty();", "Arrival.PrepareOcean(", "Probe.AtOcean=GroundBytes()",
                   "OceanMesh->CreateMeshSection_LinearColor", "Populate(P);", "Arrival.AfterPopulate(P);",
                   "ApplyWeather(Clock", "Probe.Report("]
        positions = [code.index(x) for x in markers]
        self.assertEqual(positions, sorted(positions))
        self.assertIn("#else\n"+trial.NORMAL+"\n#endif", code)
        activation = "if (Recipe.Version==3 || Recipe.Version==4) Arrival.Activate(Probe);"
        self.assertEqual(code.count("Arrival.Activate("), 1)
        self.assertLess(code.index("if (Recipe.Version<1"), code.index(activation))
        self.assertLess(code.index(activation), code.index("GroundMesh->CreateMeshSection_LinearColor"))
        if "GENESIS_FOAM_JOIN" in original:
            begin = "    // UV1.x retains"
            level = original[original.index(begin):original.index(trial.NORMAL)]
            self.assertIn("SignedUV[I].Y=2.+Feed-", level)
            self.assertEqual(code.count(level), 1)
            self.assertLess(code.index("GENESIS_FOAM_JOIN"), code.index("Arrival.PrepareOcean("))
            self.assertIn('TEXT("RiverMouth"),FLinearColor(Outflow.X,Outflow.Y,LastWetness)', code)
        self.assertNotIn("P[", code[positions[-3]:positions[-1]])
        if "OutletEdges" in code:
            self.assertLess(code.index("Grid.Refine(A,B,C,Mid,Emit)"), code.index("Triangles=MoveTemp(Detailed)"))
            self.assertLess(code.index("Triangles=MoveTemp(Detailed)"), code.index("Arrival.PrepareOcean("))
            self.assertLess(code.index("return -P[I].Z"), code.index("Arrival.AfterPopulate(P);"))


if __name__ == "__main__":
    unittest.main()
