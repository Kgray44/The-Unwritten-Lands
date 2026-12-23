from pathlib import Path
from tempfile import TemporaryDirectory
import unittest
from WindSpecies import names,route,inspect
PALETTE=Path(__file__).resolve().parents[3]/"Tools/Verdant/Lantern/Palette.json"
class WindSpeciesRoute(unittest.TestCase):
    def test_all_actual_source_variants_have_distinct_six_frame_windows(self):
        n=names(PALETTE); actions=route(PALETTE).split(",")
        self.assertEqual(len(n),21)
        self.assertEqual(sum(x.endswith(":Shot") for x in actions),21*6)
        frames=[int(x.split(":")[0]) for x in actions]
        self.assertEqual(frames,sorted(set(frames)))
        for name in n:self.assertEqual(sum(("LanternWindSpecies_"+name)==x.split()[-1] for x in actions),1)
    def test_missing_source_species_not_pass(self):
        with TemporaryDirectory() as d:
            p=Path(d)/"log";p.write_text("LANTERN_ROUTE command=LanternLeave ok=1")
            with self.assertRaises(AssertionError):inspect(p,PALETTE)
if __name__=="__main__":unittest.main()
