"""Source boundaries and synthetic instrumented pair and packaged logs."""
import unittest
from .Archive import Ground as g
from .Archive.TestGround import event, pair, smoke
from . import StagePatch, StageReplay


def probe(mode, stage=False, layout=False, packaged=False):
    text = smoke("") if packaged else pair()
    controls = "-Ground" + mode + (" -GroundLayout" if layout else "") + (" -GroundStage" if stage else "")
    lines = text.replace("-unattended", "-unattended " + controls).splitlines(True)
    out = []
    for line in lines:
        out.append(line)
        if "GENESIS_CREEK length" in line and layout:
            frame = int(g.STAMP.match(line)[2])
            out.append(event(frame, "LogTemp: Display: GENESIS_GROUND_LAYOUT active=1 "
                             "patches=263 nodes=68465 fans=132 indices=802788"))
        if "GENESIS_ISLAND digest" not in line:
            continue
        frame = int(g.STAMP.match(line)[2])
        body = "-1" if frame == 0 and not packaged else "3"
        if mode == "verify":
            details = f"CHECK stage={int(stage)} ground={'ab'*20} sea={'cd'*20} body={body}"
        else:
            ms = "0.0000" if body == "-1" else "1.2345"
            details = (f"COST stage={int(stage)} hash_ms={ms} register_ms={ms} section_ms=7.9000 "
                       f"soil_ms=0.0900 body_registered={body} body_section={body} "
                       "bytes_section=33000000 bytes_ocean=16000000 bytes_populate=1600000")
        out.append(event(frame, "LogTemp: Display: GENESIS_GROUND_" + details))
    return "".join(out)


class StageTests(unittest.TestCase):
    def test_original_order_and_lifetime(self):
        candidate = StagePatch.generate(probe=True)
        anchors = ("BuildCreek(P,", "Hash.Update(", "Surface->RegisterComponent();", "Probe.AtSection=",
                   "GroundMesh->CreateMeshSection_", "auto* SoilMaterial=", "double CollisionEnd =",
                   "Bed.Empty();", "AddOffshore(k%Width", "Coast::ShoreGrid", "Probe.AtOcean=",
                   "OceanMesh->CreateMeshSection_", "GENESIS_SEA vertices", "WaterP.Empty();",
                   "Probe.AtPopulate=", "Populate(P);", "Ready = true;", "GENESIS_ISLAND digest=",
                   "Probe.Report(")
        offsets = [candidate.index(x) for x in anchors]
        self.assertEqual(offsets, sorted(offsets))
        for alias in ("GroundPoints", "GroundFaces"):
            self.assertNotIn(alias + ".Empty()", candidate)
        self.assertNotIn(" P.Empty()", candidate)
        self.assertIn("Surface->bUseAsyncCooking = false", candidate)
        with self.assertRaises(ValueError):
            StagePatch.island(candidate)
        self.assertEqual(StagePatch.generate().count("+++ b/"), 1)

    def test_detached_both_routes(self):
        test = StageReplay.generate()
        self.assertEqual(test.count("Coast::ShoreGrid<Width>"), 2)
        self.assertIn("-SignedUV[k].X", test)
        self.assertIn("0x65c76b9bu", test)
        self.assertNotIn("NewObject", test)

    def test_equivalence_requires_same_route_and_hashes(self):
        for packaged in (True, False):
            base = g.parse(probe("verify", packaged=packaged), mode="verify")
            for stage, layout in ((True, False), (False, True), (True, True)):
                raw = probe("verify", stage, layout, packaged)
                valid = g.parse(raw, mode="verify")
                diff = g.verify(base, valid)
                self.assertEqual(len(diff["matched"]), 1 if packaged else 3)
                self.assertNotIn("ab"*20, str(diff))
                with self.assertRaises(ValueError):
                    g.verify(base, g.parse(raw.replace("cd"*20, "dc"*20, 1), mode="verify"))
                with self.assertRaises(ValueError):
                    g.parse(raw)
            with self.assertRaises(ValueError):
                g.verify(base, base)

    def test_split_clocks(self):
        for packaged in (True, False):
            result = g.parse(probe("audit", True, True, packaged), mode="audit")
            self.assertTrue(result["stage"] and result["layout"])
            role = "packaged_development" if packaged else "pie_peer"
            self.assertEqual(result["roles"][role]["combined_ground_ms"], 78)
            self.assertEqual(result["roles"][role]["section_ms"], 7.9)
            self.assertNotIn("cook_ms", result["roles"][role])

    def test_reject_bad_roles_and_leaked_flags(self):
        raw = probe("audit", True, True)
        for key, bad in (("section_ms=7.9000", "section_ms=9.9000"), ("body_section=3", "body_section=0"),
                         ("hash_ms=1.2345", "hash_ms=45.0000"), ("bytes_ocean=16000000", "bytes_ocean=0"),
                         ("stage=1", "stage=0"), ("active=1", "active=0"), ("fans=132", "fans=134"),
                         ("-Groundaudit", "-Groundaudit -Groundverify"), ("-GroundLayout", ""),
                         ("-GroundStage", "-GroundStage -GroundStage"), ("COST", "CHECK")):
            with self.subTest(key=key), self.assertRaises(ValueError):
                g.parse(raw.replace(key, bad, 1), mode="audit")


if __name__ == "__main__":
    unittest.main()
