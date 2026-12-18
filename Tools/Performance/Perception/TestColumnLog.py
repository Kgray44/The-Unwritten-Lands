"""Synthetic 60 Hz reader checks, including the 082 duplicate frame prefix."""
import unittest
from unittest.mock import patch

from . import ColumnLog as C
from .TestFordReturn import row
from .TestSleeve import fixture as steering


def fixture(native=True):
    world = C.Ford.WORLD
    command = C.NATIVE if native else C.COMMAND
    lines = ["LogInit: Command Line: "+command.replace("PORT", "123")]
    if native:
        lines += ['[0][  0]r.Water.SingleLayer.'+k+' = "1"   LastSetBy: Test' for k in C.WATER]
    drainage = "DRAINAGE version=7 raw_m=1.00"
    island = "ISLAND digest=84a44bd3 vertices=66049 sample_ms=1"
    lines += [row(0, drainage), row(0, "ROOTS tile=2/2 kept=9 seated=0 narrowed=0 initial_cm=0.000 residual_cm=0.00000"),
              row(0, island), "LogPlayLevel: Creating play world package: "+world,
              "LogWorld: Bringing World "+world, row(1, drainage), row(1, island),
              "PIE: Play in editor total start time 0.5 seconds."]

    def tiles(phase, frames):
        n, total, fits, batches, plants = C.CHECKPOINTS[phase]
        for j in range(n):
            i = j+sum(x[0] for x in C.CHECKPOINTS[:phase])
            frame = frames[j*len(frames)//n]
            amount = total//n+int(j < total % n)
            tile = f"tile={i%9-4}/{i//9-4} kept={amount} "
            lines.append(row(frame, "ROOTS "+tile+"seated=1 narrowed=0 initial_cm=0.200 residual_cm=0.00000"))
            if j < fits:
                lines.append(row(frame, "GRASS_FIT "+tile+"trimmed=1 removed=0 fringe=0 placement_us=47.50"))
        x, y = C.EYES[phase]
        lines.append(row(frames[-1], f"MEADOW eye={x}/{y} tiles={batches} batches={batches} "
                                     f"patches={plants} lod_scale=0.70"))

    # Emit work before that update's FOAM_BATCH, even on the duplicate prefix.
    tiles(0, [2, *range(9, 100, 6)])
    lines.append(row(121, C.RECIPE, True))
    changes = {}
    for phase, frames in enumerate(([123, 129, 135, 141]+([147] if native else []),
                                    list(range(297, 346, 6)), [663], [783]), 1):
        start = len(lines)
        tiles(phase, frames)
        for line in lines[start:]:
            frame = int(C.Pair.ROW.fullmatch(line)[1])
            if frame == 321 and not native:
                line = line.replace("[321]", "[322]")
            changes.setdefault(frame-1, []).append(line)
        del lines[start:]

    # Rebase the existing buffered-release fixture to world ticks 480 and 3798.
    motion = {}
    for line in steering().splitlines():
        if "GENESIS_STEER " in line or "GENESIS_AXIS_GAP " in line:
            frame, event = C.Sleeve.ROW.fullmatch(line).group(1, 3)
            tick = (int(frame)-985) % 1000+480 if not 303 <= int(frame) <= 330 else int(frame)-303+3798
            motion.setdefault(tick, []).append(row(tick+1, event))

    schedule = {t+120: action for action, t in C.Pair.FULL}
    shot = 10
    for tick in range(121, 3932):
        frame = 322 if not native and tick == 320 else tick+1
        stamp = f"{tick/60:.5f}"
        lines.extend(changes.get(tick, []))
        lines.append(row(frame, f"FOAM_BATCH t={stamp} wet=0.000000 probes=42"))
        if tick == 326:
            lines.append(row(frame, "FOAM_STEP sample"))
        lines.extend(motion.get(tick, []))
        if tick-1 in C.Ford.VIEWS:
            shot += 1
            lines.append(f'[0][{frame%1000:3d}]LogCore: Display: Tracing Screenshot "ScreenShot{shot}" taken with size: 2048 x 1280')
        if action := schedule.get(tick):
            legs = 0 if action in ("rock", "ford", "dry") else 2
            speed = 237.5 if action == "+D" else 430 if action in ("turn", "-D", "-W") else 0
            lines.append(row(frame, f"FORD {action} t={(tick-120)/60:.4f} legs={legs} speed={speed:.2f}", True))
        if tick in C.Ford.VIEWS:
            site = 0 if action == "rock" else 2 if action == "side" else 1
            x, y, z, pitch, yaw = C.POSE[site]
            lines.append(row(frame, f"FOAM_VIEW {action} t={stamp} x={x:.4f} y={y:.4f} z={z:.4f} "
                             f"pitch={pitch:.5f} yaw={yaw:.5f} fov=90.0000 control=0 hidden=0 width=2048 height=1280 "
                             "cx=1024.00000 cy=640.00000 rx=1137.77800 ry=-0.00050 ux=0.00000 uy=-1137.77800", True))
        if tick == 3930:
            lines += [row(frame, "FORD continuous=3574 peak_rad=0.168335", True),
                      row(frame, "CONTACT_SURVEY PASS", True)]
    lines.extend(["LogWorld: BeginTearingDown for "+world, "LogExit: Exiting.", "Log file closed,"])
    return "\n".join(lines)


class ColumnTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.native, cls.control = fixture(), fixture(False)

    def reject(self, old, new, control=False):
        text = self.control if control else self.native
        self.assertIn(old, text)
        with self.assertRaises(ValueError):
            C.parse(text.replace(old, new, 1))

    def test_archive_contract_and_preview_separation(self):
        native = C.parse(self.native.replace("\n", "\r\n"))
        old = C.parse(self.control)
        self.assertEqual([s["frame"] for s in native], [99, 147, 345, 663, 783])
        self.assertEqual(old[1]["frame"], 141)
        self.assertEqual([len(s["views"]) for s in native], [0, 3, 4, 3, 4])
        self.assertEqual([len(s["added"]) for s in native], [48, 11, 19, 3, 0])
        self.assertNotIn((2, 2), native[0]["added"])
        self.assertEqual(native[-1]["totals"], (58, 58, 5246))
        self.assertEqual(native[-1]["views"][0]["t"], 62.1)
        self.assertEqual(native[-1]["views"][0]["ry"], -.0005)
        for a,b in zip(old, native):
            self.assertEqual(a["added"], b["added"])
            self.assertEqual(a["views"], b["views"])

    def test_waterline_runs_require_separate_identity(self):
        for extra in ("CHANNEL_ROCK x=1", "FOAM_RIM t=2.55000", "WAKE_TRIAL low gain=0.000000",
                      "LIMB_SLOPE trial=0"):
            with self.assertRaises(ValueError):
                C.parse(self.native.replace("GENESIS_FOAM_STEP", "GENESIS_"+extra+"\n"+row(327,"FOAM_STEP")))
        with self.assertRaises(ValueError):
            C.parse(self.native, waterline=True)

    def test_boundary_is_a_separate_current_control(self):
        lines = [row(0,"DRAINAGE version=7"), "LogPlayLevel: Creating play world package: test",
                 row(1,C.GRID),row(1,C.BOUNDARY),row(1,"DRAINAGE version=7")]
        C.check_boundary(lines,5)
        for changed in (lines[:-2]+lines[-1:], lines[:3]+lines[2:], lines[:3]+[row(0,C.BOUNDARY)]+lines[4:],
                        lines[:2]+[row(1,C.GRID.replace("reversed=0","reversed=1"))]+lines[3:],
                        lines[:3]+["unexpected"]+lines[3:],
                        lines[:3]+[row(1,C.BOUNDARY.replace("failures=0","failures=1"))]+lines[4:]):
            with self.assertRaises(ValueError):
                C.check_boundary(changed,len(changed))
        with self.assertRaises(ValueError):
            C.parse(self.native, boundary=True)
        with self.assertRaises(ValueError):
            C.parse(self.native+"\n"+lines[3])

    def test_solo_waterline_clock(self):
        from .TestReceipt import windward
        build = windward()[0].splitlines()[2:14]
        events = []
        for frame in (0,1):
            for line in build:
                body = line.split("GENESIS_",1)[1]
                events.append(row(frame, body))
                if body.startswith("ROCK_FLOW "):
                    events.append(row(frame, C.Windward.ROCK))
        events += ["PIE: Play in editor total start time 0.5 seconds."]
        events += [row(f, "MEADOW eye=fixture") for f in C.SETTLED[1]]
        markers = []
        for t in range(153, 153+2715):
            stamp = f"t={t/60:.5f}"
            markers.append("GENESIS_FOAM_RIM "+stamp+" sample")
            events.extend((row(t+1,"FOAM_BATCH "+stamp+" wet=0.000000 probes=42"),
                           row(t+1,markers[-1].removeprefix("GENESIS_"))))
        events.append("LogWorld: BeginTearingDown for fixture")
        text = "\n".join(events)
        with patch.object(C,"RIM", C.sha256("\n".join(markers).encode()).hexdigest()):
            self.assertEqual(C.check_waterline(text), C.SETTLED[1])
            for old,new in ((C.Windward.ROCK, "CHANNEL_ROCK invalid"),
                            ("[154]LogTemp: Display: GENESIS_FOAM_RIM", "[155]LogTemp: Display: GENESIS_FOAM_RIM"),
                            ("t=2.55000 sample", "t=2.55000 other"), ("[ 81]", "[ 87]")):
                with self.assertRaises(ValueError):
                    C.check_waterline(text.replace(old,new,1))

    def test_control_identity_and_closure(self):
        for a, b in (("version=7", "version=6"), ("84a44bd3", "84a44bd2"),
                     ("84.0, 7)", "84.0, 6)"), ("-FleckProjection", "-FleckShower"),
                     ('VSMFiltering = "1"', 'VSMFiltering = "0"'), ("Log file closed,", ""),
                     ("wet=0.000000", "wet=0.000100"), ("UEDPIE_0", "UEDPIE_1")):
            self.reject(a, b)

    def test_clock_rejects_nearby_duplicate_and_gap(self):
        self.reject("[322]LogTemp: Display: GENESIS_FOAM_BATCH t=5.33333",
                    "[321]LogTemp: Display: GENESIS_FOAM_BATCH t=5.33333", True)
        self.reject("FOAM_BATCH t=5.35000", "FOAM_BATCH t=5.33333", True)
        self.reject("FOAM_BATCH t=65.51667", "FOAM_BATCH t=65.53333")
        self.reject("FORD low t=9.0000", "FORD low t=9.0200")

    def test_camera_controls_and_projection(self):
        for a,b in (("hidden=0", "hidden=1"), ("rx=1137.77800", "rx=nan"),
                    ("ry=-0.00050", "ry=0.00050"), ("width=2048", "width=1920"),
                    ("pitch=-41.56300", "pitch=-41.56300 pitch=45.00000"),
                    ("rock t=3.70000", "rock t=3.90000"), ("[224]LogCore", "[225]LogCore"),
                    ("ScreenShot12", "ScreenShot11"), ("idle t=62.10000", "side t=62.10000")):
            self.reject(a,b)

    def test_wrong_meadow_work_cannot_be_filled_from_preview(self):
        for a,b in (("ROOTS tile=-4/-4", "ROOTS tile=-3/-4"), ("GRASS_FIT tile=-4/-4", "ignored"),
                    ("kept=83", "kept=84"), ("eye=-325/0", "eye=-320/0"), ("patches=4542", "patches=4543"),
                    ("[663]LogTemp: Display: GENESIS_MEADOW", "[664]LogTemp: Display: GENESIS_MEADOW")):
            self.reject(a,b)


if __name__ == "__main__":
    unittest.main()
