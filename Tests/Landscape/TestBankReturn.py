"""Reader controls only. No generation, engine, or graphics verdict."""
import unittest
from BankReturn import compare, commands


def run(bank):
    world = "A"*32 if bank else "B"*32
    count, bodies, ids = (9030,8702,"c3ac4f2452d0c2f1") if bank else (8922,8594,"2f28620e5b94821d")
    lines = [f"WILDWOOD_FOREST trees={count} bodies={bodies} ids={ids} digest=845b1ddb",
             f"WOODLAND_SEATS total={count} missing=0", f"WILDWOOD_CANOPY parents={count} snapshot=abc",
             "WOODLAND_NURSERY_READY complete=1", "WOODLAND_FRINGE_READY complete=1",
             "WOODLAND_BANK complete=1 alder=2 willow=10", f"WOODLAND_LANDED id={world}",
             f"WOODLAND_INPUT id={world}", "VERDANT_ARRIVAL placed=1 fallback=0"]
    if bank:
        lines += [f"WOODLAND_RIVER_SITE id={876182765722+i} side={(-1)**i} axis_m=10 grade=.15"
                  for i in range(108)]
        lines.append(f"BANK_GPU world={world} snapshot=abc requested=108 received=108 verified=108 max_pivot_mm=.016 current=1")
    for i in range(39):
        y=-2*min(i,38-i)
        lines.append(f"LL_STRATA n={i} world={world} digest=845b1ddb edition={int(bank)} stamp=abc "
                     f"xy=0,{y} z=12 route_m={41+y} shade=.4")
    for i in range(11):
        lines.append(f"RIDGE_EYE detached=0 xyz=130,{[-2500,-3750][i>=5]},1290 "
                     f"direction=-8,{-90 if i<6 else 90} fov=83 sun=24,132,5 rain=0 cloud=.25")
    lines.append("GENESIS_NOTICE Waymark saved")
    return "".join("LogTemp: Display: "+line+"\n" for line in lines)+"Log file closed,"


class BankTest(unittest.TestCase):
    def test_path(self):
        cmds=commands().split(",")
        times=[int(s.split(":")[0]) for s in cmds]
        self.assertEqual(sorted(set(times)), times)
        self.assertEqual(sum(s.endswith("RidgeEye") for s in cmds), 11)
        self.assertEqual(compare(run(False),run(True))[1]["adults"],108)
        alternate=commands(True).split(",")
        self.assertEqual(len(alternate), len(cmds)+3)
        self.assertEqual(alternate[alternate.index("399:Genesis.BookRoute Frame"):],
                         cmds[cmds.index("399:Genesis.BookRoute Frame"):])
        with self.assertRaises(ValueError):
            compare(run(False),run(True),True)

    def test_refusals(self):
        control, trial = run(False), run(True)
        for old,new in [("verified=108","verified=107"),("received=108","received=0"),
                        ("current=1","current=0"),(".016",".251"),("snapshot=abc","snapshot=other"),
                        ("id=876182765722","id=876182765724"),("n=19 ","n=18 "),
                        ("xy=0,-38","xy=0,0"),("route_m=3 ","route_m=24 "),("edition=1","edition=0"),
                        ("130,-2500","134,-2500"), ("detached=0","detached=1"),("fov=83","fov=84"),
                        ("rain=0","rain=.1"), ("missing=0","missing=1"), ("Waymark saved","failed"),
                        ("Log file closed,",""),("fallback=0","fallback=1")]:
            with self.subTest(old=old), self.assertRaises(ValueError):
                compare(control,trial.replace(old,new,1))


if __name__=="__main__":
    unittest.main()
