"""Run with python -B Tools/Performance/Motion/Trace/TestMotionPatch.py."""
import re
import unittest

if __package__:
    from . import MotionPatch as patch
else:
    import MotionPatch as patch


class MotionPatchChecks(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.old = {name: (patch.ROOT / patch.SOURCE / name).read_text(encoding="utf-8")
                   for name in patch.BLOBS}
        cls.new = {name: patch.generate(probe=name) for name in cls.old}

    def test_drift_and_double_application_refused(self):
        for name, original in self.old.items():
            for changed in (original + "// edit\n", self.new[name]):
                with self.assertRaises(ValueError):
                    patch.instrument(name, changed)

    def test_only_additions_in_two_files(self):
        diff = patch.generate()
        self.assertEqual(re.findall(r"^\+\+\+ b/(.*)$", diff, re.M),
                         [patch.SOURCE + name for name in patch.BLOBS])
        self.assertFalse(re.search(r"^-(?!-- )", diff, re.M))
        for name, body in self.new.items():
            original = self.old[name]
            self.assertEqual(re.findall(r"^.*UE_LOG.*$", original, re.M),
                             re.findall(r"^.*UE_LOG.*$", body, re.M))
            self.assertEqual(body.count("{") - body.count("}"), 0)
            self.assertEqual(body.count("Rand("), original.count("Rand("))
            self.assertEqual(body.count("WaterAt("), original.count("WaterAt("))
            self.assertEqual(body.count("FloorAt("), original.count("FloorAt("))
            self.assertEqual(body.count("FPlatformTime::Seconds()"), original.count("FPlatformTime::Seconds()"))

    def test_development_and_runtime_gates(self):
        for body in self.new.values():
            self.assertIn("#if UE_BUILD_DEVELOPMENT", body)
            self.assertIn("#if CSV_PROFILER_STATS", body)
            self.assertIn('TEXT("MotionTrace")', body)
            self.assertIn("TRACE_CPUPROFILER_EVENT_SCOPE_CONDITIONAL(Tag,bMotionTrace)", body)
            self.assertIn("CSV_SCOPED_TIMING_STAT_CONDITIONAL(ULMotion,Tag,bMotionTrace)", body)
            self.assertIn("if (bMotionTrace) { CSV_CUSTOM_STAT(", body)
            self.assertIn("ECsvCustomStatOp::Accumulate", body)
            self.assertTrue(body.endswith(patch.END))
        both = "".join(self.new.values())
        self.assertEqual(both.count("CSV_DEFINE_CATEGORY(ULMotion,false)"), 1)
        self.assertEqual(both.count("CSV_DECLARE_CATEGORY_EXTERN(ULMotion)"), 1)
        names = re.findall(r"UL_MOTION_(?:BEGIN|SCOPE)\((UL_\w+)\)", both)
        expected = ("Footfall FootfallEmit SprayInitialize SprayCreate SpindriftTick Spray SprayEmit "
                    "SprayPrepare SprayUpdate Rainfall RainInitialize RainPrepare RainRebuild RainCreate RainUpdate")
        self.assertCountEqual(names, ["UL_" + label for label in expected.split()])
        self.assertEqual(len(names), len(set(names)))

    def test_section_boundaries(self):
        for name, phase, section in (("Spindrift.cpp", "Spray", 0), ("Rainfall.cpp", "Rain", 1)):
            body = self.new[name]
            prepare = body.index("UL_MOTION_SCOPE(UL_" + phase + "Prepare);")
            end = "    {\n        UL_MOTION_SCOPE(UL_SprayUpdate);" if section == 0 else "    const double Submit=Audit"
            close = body.index("\n    }\n" + end, prepare)
            self.assertIn("for (", body[prepare:close])
            self.assertNotIn("UpdateMeshSection(", body[prepare:close])
            self.assertNotIn("CreateMeshSection(", body[prepare:close])
            for op in ("Create", "Update"):
                start = body.index(f"UL_MOTION_SCOPE(UL_{phase}{op});")
                call = body.index(f"{op}MeshSection({section},")
                self.assertLess(start, call)
                self.assertEqual(body[start:call].count("\n"), 1)
            self.assertIn(f"UL_MOTION_COUNT({phase}WrittenQuads,", body)
            self.assertIn(f"UL_MOTION_COUNT({phase}SubmittedQuads,", body)
        spray = self.new["Spindrift.cpp"]
        self.assertLess(spray.index("Rainfall(Eye,"), spray.index("UL_MOTION_SCOPE(UL_Spray);"))
        self.assertLess(spray.index("UL_FootfallEmit"), spray.index("UL_MOTION_COUNT(FootfallEmitted,Number)"))
        self.assertLess(spray.index("UL_MOTION_COUNT(FootfallEmitted,Number)"), spray.index("GENESIS_FOOTFALL"))


if __name__ == "__main__":
    unittest.main()
