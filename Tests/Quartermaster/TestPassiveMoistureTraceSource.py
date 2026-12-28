from pathlib import Path
import unittest
class PassiveTraceSource(unittest.TestCase):
    def test_existing_model_and_read_only(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Quartermaster/PassiveMoistureTrace.h").read_text()
        for v in ('#include "MaterialMoisture.h"',"!ValidMoisture(p)","p.Revision!=1","i.KilnWatts || i.EnergyBudgetJ || i.ControlSafe","CalculateMoisture(p.LastStartPpm,sample)","plot.Samples[plot.Last].Ppm!=p.Ppm"):
            self.assertIn(v,s)
        for v in ("AdvanceMoisture(","Commit(","MoveMembers(","NaturalSourceKey","PickupExposure::Match","/Game/","D:/","C:/"):
            self.assertNotIn(v,s)
    def test_public_cursor(self):
        s=(Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/Quartermaster/PassiveMoistureTrace.h").read_text()
        self.assertIn("Last<=8 && Focus>=0 && Focus<=Last",s)
if __name__=="__main__":unittest.main()
