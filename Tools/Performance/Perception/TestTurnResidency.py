"""Replay, perturb and reject synthetic receipts for the separate Core trial."""
import unittest
from unittest.mock import patch

from . import TurnResidency as M, TurnCompare as C
from .TestTurnWork import native


def fake_headers(rows):
    out = []
    hits = 0
    for row in rows:
        prefix = f"[2026.12.18-06.00.00:000][{row['frame']%1000:3}]LogTemp: Display: GENESIS_"
        out.append(prefix+"TURN_WORK {}")
        if row["added"]:
            hits += row["seq"] != 1
            out.append(prefix+f"REUSE hits={hits} plants={hits} payload=27648 map=144 retired=0")
    return "\n".join(out)


class Cache(unittest.TestCase):
    def setUp(self):
        self.rows = [r for _,r in native()]
        self.text = fake_headers(self.rows)

    def test_real_order_and_bare(self):
        reports = M.status(self.text,self.rows)
        result = M.study(self.rows,2.,reports)
        self.assertTrue(result["checked_reuse"])
        self.assertIsNone(result["measured_savings_ms"])
        self.assertEqual(result["observed_at_addition"]["peak_retired"],0)
        self.assertEqual([m["measured_hits"] for m in result["models"]],[2,2,2,0])
        full = result["models"][1]
        self.assertEqual(full["checked_reports"],3)
        self.assertEqual(full["peak_retired"],1)
        self.assertEqual(full["measured_plants"],2)
        self.assertEqual(full["peak_payload_bytes"],27648)
        # The first arrival is a miss, both returns cost the same number of
        # bytes and no bare input ever enters the store.
        self.assertEqual(full["refused"],0)
        self.assertEqual(result["models"][3]["refused"],4)

    def test_policy_follows_exact_source_set(self):
        def response(meadow, header, work=M.WORK):
            return ("100644 blob fc2e79f14cbe90ddab78860a3c391dc46c8d35b2\tSource/UnwrittenLands/Island.cpp\n"
                    f"100644 blob {meadow}\tSource/UnwrittenLands/Meadow.cpp\n"
                    f"100644 blob {header}\tSource/UnwrittenLands/Performance/Perception/MeadowResidency.h\n"
                    f"100644 blob {work[0]}\tSource/UnwrittenLands/Performance/Perception/TurnWork.h\n"
                    f"100644 blob {work[1]}\tSource/UnwrittenLands/Performance/Perception/TurnWorkUE.h\n"
                    +"".join(f"100644 blob {v}\tSource/UnwrittenLands/{k}\n" for k,v in M.GROUND.items())).encode()
        old, current, long, cold, bed = M.STRATEGIES
        with patch.object(M.subprocess,"check_output") as git:
            for pair,ttl in ((old,6500000),(current,6500000),(long,11000000)):
                git.return_value = response(*pair)
                self.assertEqual(M.policy("a"*40),(ttl,None))
            git.return_value = response(*cold,work=M.COLD_WORK)
            self.assertEqual(M.policy("a"*40),(11_000_000,"placement"))
            git.return_value = response(*bed,work=M.BED_WORK)
            self.assertEqual(M.policy("a"*40),(11_000_000,"bed"))
            git.return_value = git.return_value.replace(M.GROUND["Creek.cpp"].encode(),b"0"*40)
            with self.assertRaises(ValueError):
                M.policy("a"*40)
            for pair,work in ((cold,M.WORK),(current,M.COLD_WORK),(cold,(M.WORK[0],M.COLD_WORK[1])),
                              (bed,M.COLD_WORK),(cold,M.BED_WORK)):
                git.return_value = response(*pair,work=work)
                with self.assertRaises(ValueError):
                    M.policy("a"*40)
            git.return_value = response(old[0],long[1])
            for rev in ("a"*40,"--unknown","7"*39):
                with self.assertRaises(ValueError):
                    M.policy(rev)
            git.return_value = response(*long).replace(b"100644",b"120000")
            with self.assertRaises(ValueError):
                M.policy("a"*40)

    def test_same_wall_work_separate_simulation_clock(self):
        # The synthetic sweep has two returns after 360 ticks. Stretch the
        # observed time in the second interval without shifting either key.
        for row in self.rows[229:]:
            row["wall_us"] += 5_000_000
        reports = M.status(self.text,self.rows)
        long = M.study(self.rows,2.,reports,lifetime=M.LONG_US)
        self.assertEqual(long["models"][1]["ttl_s"],11.)
        self.assertEqual([v["candidate_hits"] for v in long["sensitivity"]],[1,2,2,2])
        self.assertEqual(long["return_ages"]["max_observed_us"],11_000_000)
        self.assertEqual(long["return_ages"]["max_simulation_us"],6_000_000)
        with self.assertRaises(ValueError):
            M.study(self.rows,2.,reports,lifetime=M.LIFETIME_US)
        for row in self.rows[229:]:
            row["wall_us"] += 1
        self.assertEqual(M.ages(self.rows,120)["beyond_11s_observed"],1)
        with self.assertRaises(ValueError):
            M.study(self.rows,2.,reports,lifetime=M.LONG_US)
        with self.assertRaises(ValueError):
            M.study(self.rows,2.,lifetime=12_000_000)

    def test_single_requires_explicit_arm(self):
        with patch.object(C,"acquire") as acquire:
            acquire.return_value = dict(storage="implicit")
            with self.assertRaises(ValueError):
                M.audit(("work","",{}),"a"*40)
            with self.assertRaises(ValueError):
                M.audit(("track","",{}),"a"*40)
            acquire.assert_called_once()

    def test_bad_timeline(self):
        lines = self.text.splitlines()
        for text in ("\n".join(lines[1:]), "\n".join(lines[:1]+lines[2:]),
                     "\n".join(lines[:2]+lines[1:]), "\n".join(lines[:1]+[lines[1].replace("[  6]","[  7]")]+lines[2:]),
                     self.text+"\n"+lines[1], self.text.replace("REUSE hits","REUSE # hits"),
                     self.text.replace("REUSE hits","reuse hits"),self.text+"\n"+lines[0]):
            with self.assertRaises(ValueError):
                M.status(text,self.rows)
        # A missing status at frame suffix zero must also fail.
        data = [self.rows[0] | dict(frame=1000)]
        with self.assertRaises(ValueError):
            M.status(fake_headers(data).splitlines()[0],data)

    def test_forged_middle_report_same_end(self):
        for field in ["hits=1","plants=1","payload=27648","map=144","retired=0"]:
            wrong = self.text.splitlines()
            i, = [i for i,v in enumerate(wrong) if "REUSE hits=1" in v]
            wrong[i] = wrong[i].replace(field,field.split("=")[0]+("=1" if field=="retired=0" else "=0"))
            reports = M.status("\n".join(wrong),self.rows)
            with self.assertRaises(ValueError):
                M.study(self.rows,2.,reports)

    def test_expiry_and_exclusion(self):
        # Retirement at index 49, return at 109. TTL includes exact endpoint.
        for row in self.rows[109:]:
            row["wall_us"] += 500_000
        self.assertEqual(M.replay(self.rows,120)[0]["measured_hits"],2)
        for row in self.rows[109:]:
            row["wall_us"] += 1
        self.assertEqual(M.replay(self.rows,120)[0]["measured_hits"],1)
        with self.assertRaises(ValueError):
            M.study(self.rows,2.,M.status(self.text,self.rows))

    def test_retirement_permutation_and_budget(self):
        rows = []
        def emit(removed,added):
            rows.append(dict(game=(6+6*len(rows))/60, wall_us=100000*len(rows), removed=removed,
                             added=[[k,10,144,13824,1280,0] for k in added]))
        for i in range(0,24,4):
            emit([],range(1+i,5+i))
        emit([],[25])
        emit(list(range(1,26)),[])
        emit([],[1])
        small,large,_,empty = M.study(rows,42/60)["models"]
        self.assertEqual((small["measured_hits"],small["descending_hits"]),(0,1))
        self.assertEqual(large["measured_hits"],1)
        self.assertEqual(large["descending_changed_decisions"],0)
        self.assertEqual(empty["peak_payload_bytes"],0)

    def test_trial_switch_is_a_control(self):
        # No parsing privilege is gained by changing comparison controls.
        a = dict(controls=[],storage="stock",arm="work")
        for owner,flag,arm in (("core","implicit","work"),("optimization","reuse","work"),("core","reuse","proof")):
            with self.assertRaises(ValueError):
                C.compare(a, a | dict(storage=flag,arm=arm),owner)


if __name__ == "__main__":
    unittest.main()
