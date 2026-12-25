import unittest
from pathlib import Path
H=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/WildwoodStudio/StudioRiverNativeForms.h'
class NativeForms(unittest.TestCase):
 def test_measured_geometry_not_name_or_bounds_alone(self):
  text=H.read_text(encoding='utf-8-sig')
  for x in ('VerifiedBounds','OccupiedColumn','p.Upper<=p.Lower','q.Wet||q.Channel','!clear(X,Y)','out.Exposed*2<cols.size()','No wet rock','Form::MajorLandform','v.Grass=w.SmallPlant*open','v.Flower=w.SmallPlant*Ramp'):
   self.assertIn(x,text)
  self.assertNotIn('SetWorldScale',text)
if __name__=='__main__':unittest.main()
