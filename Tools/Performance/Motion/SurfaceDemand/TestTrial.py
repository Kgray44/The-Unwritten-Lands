"""Guard the 066 source, experiment boundaries and observer schema."""
import re
import subprocess
import tempfile
from pathlib import Path
import unittest
from . import Trial as T


def select(text, enabled):
    # Only the newly inserted guard. Keep existing WITH_EDITOR blocks verbatim.
    pattern = re.escape(T.GATE)+"\n(.*?)\n#endif\n"

    def expand(match):
        body, _, fallback = match[1].partition("\n#else\n")
        code = body if enabled else fallback
        return code+"\n" if code else ""

    return re.sub(pattern, expand, text, flags=re.S)


class Observer(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.files = T.load(T.ROOT)
        cls.before = cls.files[T.RAIN]
        cls.patch = T.instrument(cls.files)
        cls.live = select(cls.patch, True)

    def test_disabled_and_outside(self):
        self.assertEqual(select(self.patch, False), self.before)
        self.assertTrue(self.live.startswith(self.before.split(T.ROOM)[0]))
        self.assertEqual(self.live.split(T.ANCHOR)[1].split(T.EMIT)[0],
                         self.before.split(T.ANCHOR)[1].split(T.EMIT)[0])
        self.assertTrue(self.live.endswith(self.before.split(T.EMIT)[-1]))

    def test_preserve_original_loop(self):
        # Ignoring inserted lines, every original line in order, replacing
        # only the ticket rate. No extra draw, aging on visible, or probe.
        original = self.before.replace(T.TICKET, T.TICKET.replace("Coast->RainImpactRate", "TrialRate"))
        lines = iter(self.live.splitlines())
        for line in original.splitlines():
            self.assertIn(line, lines)
        for token in ("WaterAt(", "Range(", "WaterTickets(", "WaterBeads.Add(", "Quad(",
                      "WaterBeads.RemoveAtSwap(", "WaterSlots(", "WaterCredit="):
            self.assertEqual(self.live.count(token), original.count(token), token)
        self.assertEqual(self.live.count("B.Age+=Delta"), original.count("B.Age+=Delta")+1)
        self.assertIn("if (Demand==2) { B.Age+=Delta; continue; }", self.live)
        self.assertIn("TrialRate=Demand==1 ? 0.f : Coast->RainImpactRate;", self.live)
        due, = [x.strip() for x in self.files["CoastRain.h"].splitlines() if "const float due=" in x]
        self.assertIn(due, self.live)

    def test_gate_timers_and_fields(self):
        for name in ("unattended", "CreekReview", "OutletCost", "RainAudit"):
            self.assertIn('!FParse::Param(Cmd,TEXT("'+name+'"))', self.live)
        self.assertIn("GetWorld()->GetNetMode()==NM_Standalone", self.live)
        self.assertIn("Coast->RainImpactRate==108.f", self.live)
        order = ("BeadStart=", T.ROOM, "DueTickets=", "WaterTickets(", "++Probes;", "WaterAt(Hit,Now)",
                 "++Births;", "WaterBeads.Add(", "++Expired;", "++Evicted;", T.EXPIRE,
                 "++Eligible;", "if (Demand==2)", T.HIDE_LINE, "BeadMs=", T.ANCHOR,
                 "const double End=", T.EMIT, "GenesisSurfaceArm")
        sites = [self.live.index(s) for s in order]
        self.assertEqual(sites, sorted(sites))
        observed = re.findall(r"CSV_CUSTOM_STAT_GLOBAL\(GenesisSurface(\w+),(.+?),ECsvCustomStatOp::Set\);",
                              self.live)
        self.assertEqual(observed, list(T.FIELDS.items()))

    def test_refuse_ambiguous_and_repeated(self):
        for source in (self.patch, self.before.replace(T.TICKET, ""), self.before+T.EXPIRE):
            with self.assertRaises(ValueError):
                T.instrument({**self.files, T.RAIN: source})

    def test_only_three_reviewed_header_pairs(self):
        added = "        int32 ObservedPlants = 0;\n        double LastFallSpeed = 0.;\n"
        marker = "        int32 LastFoot = INDEX_NONE;\n"
        stock = self.files["Horizon.h"].replace(added, "")
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            folder = root/T.SRC
            folder.mkdir(parents=True)
            for name, data in self.files.items():
                (folder/name).write_bytes(data.encode())
            stream = "    FRandomStream ImpactStream{57511};\n"
            boot = "    FRandomStream BootStream{18317};\n"
            base = self.files["Spindrift.h"].replace(boot, "")
            for extra in ("", added):
                (folder/"Horizon.h").write_bytes(T.replace(stock, marker, marker+extra).encode())
                for foot in ("", boot):
                    (folder/"Spindrift.h").write_bytes(T.replace(base, stream, stream+foot).encode())
                    if foot and not extra:
                        with self.assertRaises(ValueError):
                            T.proposal(root)
                    else:
                        self.assertEqual(T.proposal(root), T.proposal(T.ROOT))
            (folder/"Spindrift.h").write_bytes((base+"// changed\n").encode())
            with self.assertRaises(ValueError):
                T.proposal(root)
            (folder/"Spindrift.h").write_bytes(base.encode())
            (folder/"Horizon.h").write_bytes((stock+"// later edit\n").encode())
            with self.assertRaises(ValueError):
                T.proposal(root)

    def test_one_file_diff(self):
        patch = T.proposal(T.ROOT)
        self.assertEqual(patch.count("+++ b/"), 1)
        self.assertTrue(patch.startswith("--- a/"+T.SRC+T.RAIN+"\n"))
        subprocess.run(["git", "apply", "--check", "--whitespace=error", "-"], cwd=T.ROOT,
                       input=patch.encode(), check=True)
