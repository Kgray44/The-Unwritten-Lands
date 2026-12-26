import unittest
from pathlib import Path
class ReadableOwnerLabel(unittest.TestCase):
 def test_short_label_retains_owner_no_save_and_action(self):
  p=Path(__file__).resolve().parents[2]/'Source/UnwrittenLands/UI/WayfinderMenu.cpp';s=p.read_text(encoding='utf-8')
  row=s[s.index('Add((WildwoodStudio::HanamiPreview03Owner()'):s.index('else if(WildwoodStudio::ProjectEnabled',s.index('Add((WildwoodStudio::HanamiPreview03Owner()'))]
  self.assertIn('TEXT("Hanami - Rosewater")',row)
  self.assertIn('TEXT("Feedback preview 03 / no save")',row)
  self.assertIn('HanamiLocalVisitOption()',row)
  self.assertIn('PC->CanExploreCove()',row)
  self.assertNotIn('Rosewater Feedback Preview 03',row)
if __name__=='__main__':unittest.main()
