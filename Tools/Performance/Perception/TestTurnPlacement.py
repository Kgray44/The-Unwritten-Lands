"""Focused fixtures for the 092 proof-only placement partition."""
import unittest

from . import TurnPlacement as P


def work(t,seq,*entries):
    return dict(frame=1000+seq,seq=seq,game=(120+t)/60,update=120000,
                added=[[k,n,144,13824,128*n,11000] for k,n in entries])


def render(rows,skip):
    lines=[]
    for r in rows:
        prefix = f"[2026.12.18-06.00.00:000][{r['frame']%1000:3}]LogTemp: Display: GENESIS_"
        for key,count,*_ in r["added"]:
            if (r["seq"],key) not in skip:
                lines.append(prefix+f"PLACEMENT seq={r['seq']} key={key} candidates=144 habitat=110 "
                             f"fits=10 seats={count} fit_ns=1000 seat_ns={2000*bool(count)}")
        lines.append(prefix+"TURN_WORK {}")
    return lines


class Phases(unittest.TestCase):
    def setUp(self):
        self.rows = [work(0,1,(1000,6),(1001,6)),work(6,2,(501,9),(502,0)),
                     work(12,3),work(18,4,(1000,6),(1001,6)),work(1446,5,(9,4))]
        self.hits = {(18,1000,6)}
        self.lines = render(self.rows,{(4,1000)})

    def split(self, lines, combined=None):
        return P.partition("\r\n".join(lines),self.rows,120,self.hits,combined)

    def test_groups_match_totals(self):
        parts = self.split(self.lines)
        self.assertEqual(parts["measured_reuse"],1)
        self.assertFalse(parts["timings_qualified"])
        groups = parts["groups"]
        self.assertEqual([groups[n]["seats"] for n in ("opening","first","regenerated","bare","release")],
                         [12,9,6,0,4])
        self.assertEqual(groups["bare"]["other_ns"],10000)
        tot = {k:sum(g[k] for g in groups.values()) for k in P.FIELDS}
        tot["includes_warmup"] = True
        self.assertEqual(self.split(self.lines,tot),parts)
        with self.assertRaises(ValueError):
            self.split(self.lines,tot | dict(fit_ns=0))

    def test_moments_exclude_opening_and_returns(self):
        parts = self.split(self.lines)
        self.assertEqual(parts["first_visit_top_five_seat_ns"],2000)
        self.assertEqual(parts["first_visit_review"],
                         [dict(tick=6,plants=9,seat_ns=2000,place_ns=11000,update_ns=120000)])

    def test_bed_reference_checks_follow_reviewed_emitter(self):
        def inspect(lines,active=True):
            checks = {}
            result = P.partition("\n".join(lines),self.rows,120,self.hits,bed_enabled=active,checks=checks)
            return result["groups"],checks
        zeros = [s+(" bed_checks=0" if "PLACEMENT" in s else "") for s in self.lines]
        rows = [s.replace("bed_checks=0","bed_checks=30") if "key=501 " in s else s for s in zeros]
        groups,checks = inspect(rows)
        self.assertEqual(groups["first"]["bed_checks"],30)
        self.assertEqual(checks[501],30)
        self.assertEqual(inspect(zeros,False)[0]["first"]["bed_checks"],0)
        for bad in (self.lines,zeros,rows[:-2]+self.lines[-2:],
                    [s.replace("bed_checks=30","bed_checks=7") for s in rows],
                    [s.replace("bed_checks=30","bed_checks=4294967296") for s in rows],
                    [s.replace("bed_checks=0","bed_checks=8") if "seats=0" in s else s for s in rows],
                    [s.replace("bed_checks=0","bed_checks=9") if "seq=4" in s else s for s in rows]):
            with self.assertRaises(ValueError):
                inspect(bad)
        with self.assertRaises(ValueError):
            inspect(rows,False)
        with self.assertRaises(ValueError):
            self.split(rows)

    def test_misplaced_counters(self):
        lines = self.lines
        for bad in (lines[1:], lines+[lines[0]],lines[1::-1]+lines[2:],
                    render(self.rows,{(4,1001)}),render(self.rows,set()),
                    [lines[2],*lines[:2],*lines[3:]]):
            with self.assertRaises(ValueError):
                self.split(bad)

    def test_inconsistent_native_work(self):
        for old,new in (("seats=6","seats=5"), ("fit_ns=1000","fit_ns=9001"),
                        ("144","145"), ("110","9"), ("seq=1","seq=2"), ("[  1]","[  2]"),
                        ("PLACEMENT","placement"), ("key=1000","key=1001")):
            with self.subTest(field=old), self.assertRaises(ValueError):
                self.split([self.lines[0].replace(old,new)]+self.lines[1:])
        self.hits.add((6,501,9))
        with self.assertRaises(ValueError):
            self.split(render(self.rows,{(4,1000),(2,501)}))


if __name__ == "__main__":
    unittest.main()
