from pathlib import Path
import unittest
class VarioSource(unittest.TestCase):
    def test_same_interval_only(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Kestrel/Variometer.h").read_text()
        for v in ("VarioMaxIntervalS=.125","BodyZ-LastZ","Down!=LastDown","!Paired","denominator<=0.","Climb<Low-RoundingMs","Direction*Reading.EnergyMs<.25"):
            self.assertIn(v,s)
        for v in ("ApplyForce","SetVelocity","SpawnActor","/Game/","D:/","C:/"):
            self.assertNotIn(v,s)
    def test_pure(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Kestrel/Variometer.h").read_text()
        self.assertEqual([x for x in s.splitlines() if x.startswith("#include")],['#include "Aero.h"'])
if __name__=="__main__":unittest.main()
