"""Synthetic reader controls for the planted storm log."""
import unittest
from TestTimberContact import log, ROWS, WORLD, TREE
from StormPlants import check, EXPECTED


def fixture():
    rows = ROWS[:5]
    for i, key in enumerate(sorted(EXPECTED)):
        code = 412 if key==879127733646 else (503 if i<5 else 411)
        rows.append(f"STORM_PLANT generation=2 event={TREE} id={key} parent=876186304598 code={code} "
                    f"slot=4 item={i} row={10-i} distance_m=3.5 gap_mm=17 sun=.42 wetness=.83")
    return rows+[f"STORM_PLANTS world={WORLD} generation=2 requested=11 received=11 verified=11 current=1"]+ROWS[5:7]


class TestSurvey(unittest.TestCase):
    def test_survey(self):
        self.assertEqual(check(log(fixture()))["min_gap_mm"],17)
        for before, after in (("generation=2","generation=1"),(TREE,"0"),("code=503","code=411"),
                              ("item=0","item=1"),("row=10","row=9"),("distance_m=3.5","distance_m=4.01"),
                              ("parent=876186304598","parent=1"),("gap_mm=17","gap_mm=0"),("sun=.42","sun=nan"),
                              ("wetness=.83","wetness=1.01")):
            rows=fixture()
            rows[5]=rows[5].replace(before,after)
            with self.assertRaises(ValueError, msg=before):
                check(log(rows))
        for i in range(5,17):
            rows=fixture()
            del rows[i]
            with self.assertRaises(ValueError, msg=str(i)):
                check(log(rows))


if __name__=="__main__":
    unittest.main()
