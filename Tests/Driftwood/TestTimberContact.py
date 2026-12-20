"""Synthetic contacts only. A wet column alone cannot prove an underwater collision."""
import unittest

from TimberContact import read

TREE = "9537249463940356182"
WORLD, BOAT = "A"*32, "B"*32
STAMP = "935b84b7db428fe9"
EYE = (f"WOODLAND_CONTACT world={WORLD} generation=2 stamp={STAMP} event={TREE} form=451 "
       f"item=0 source=eye craft={'0'*32} water=dry t=44 bed=1 surface=none z=1.2")
HULL = (f"WOODLAND_CONTACT world={WORLD} generation=2 stamp={STAMP} event={TREE} form=451 "
        f"item=0 source=hull craft={BOAT} water=channel t=51 bed=1 surface=1.4 z=1.2")
VIEW = f"WOODLAND_VIEW generation=2 event={TREE} item=0 range_cm=388 canopy_sun=.32 side="
ROWS = ["VALLEY_GENESIS digest=845b1ddb",
        f"WOODLAND_STORM linked=1 generation=2 event={TREE} standing=876186304598",
        f"WOODLAND_BODY installed=1 version=3303 source=1 generation=2 stamp={STAMP}",
        EYE, VIEW+"-1", EYE, VIEW+"1", f"DRIFT walk id={BOAT} world={WORLD}",
        f"DRIFT transition id={BOAT} attached=1 role=5 walk=0 collision=0", HULL]


def log(rows):
    return "".join("LogTemp: Display: "+row+"\n" for row in rows)+"Log file closed,"


class TestContact(unittest.TestCase):
    def test_separation(self):
        self.assertEqual(read(log(ROWS),True)["submerged_hits"],1)
        self.assertEqual(read(log(ROWS[:7]))["hits"],0)
        for z in (0,1,1.4,1.5):
            raw = log(ROWS[:-1]+[HULL.replace("z=1.2",f"z={z}")])
            self.assertEqual(read(raw)["submerged_hits"],0)
            with self.assertRaises(ValueError):
                read(raw,True)

    def test_seat_and_time(self):
        for field in ("attached=0", "role=0", "walk=1", "collision=1"):
            name = field.partition("=")[0]
            transition = " ".join(field if v.startswith(name+"=") else v for v in ROWS[-2].split())
            with self.assertRaises(ValueError):
                read(log(ROWS[:-2]+[transition, HULL]), True)
        with self.assertRaises(ValueError):
            read(log(ROWS[:-1]+[HULL.replace("t=51", "t=43")]), True)
        with self.assertRaises(ValueError):
            read(log(ROWS[:7]+[ROWS[-2], ROWS[-3], HULL]), True)

    def test_reject(self):
        for a,b in [("item=0","item=-1"), ("item=0","item=1"), ("generation=2","generation=5"),
                    ("water=channel","water=dry"), ("bed=1","bed=nan"), ("source=hull","source=probe"),
                    ("form=451","form=454"), (WORLD, BOAT), (BOAT,WORLD), (TREE,TREE+"1"), (STAMP,STAMP+"1")]:
            with self.assertRaises(ValueError, msg=b):
                read(log(ROWS[:-1]+[HULL.replace(a,b)]))
        for row in ("WOODLAND_RETIRE generation=2","DRIFT leave recovery=0"):
            with self.assertRaises(ValueError):
                read(log(ROWS[:-1]+[row,HULL]))
        for i in range(len(ROWS)):
            with self.assertRaises(ValueError, msg=str(i)):
                read(log(ROWS[:i]+ROWS[i+1:]),True)


if __name__=="__main__":
    unittest.main()
