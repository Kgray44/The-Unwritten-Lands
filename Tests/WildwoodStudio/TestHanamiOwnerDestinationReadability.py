from pathlib import Path
import unittest
R=Path(__file__).resolve().parents[2]/"Source/UnwrittenLands/UI"
class ReadableHanami(unittest.TestCase):
 def test_only_exact_owner_label_changed(self):
  source=(R/"WayfinderMenu.cpp").read_text(encoding="utf-8")
  rows=source.split("case EFieldPage::Valleys:",1)[1].split("case EFieldPage::Confirm:",1)[0]
  self.assertIn('HanamiPreview04Owner()?TEXT("Hanami"):WildwoodStudio::HanamiLocalAttendedCommandScope()?TEXT("Hanami - Rosewater"):TEXT("Hanami - Rosewater first walk")',rows)
  self.assertIn('HanamiPreview04Owner()?TEXT("Rosewater Hollow / no save"):TEXT("Flowering grove / independent no save")',rows)
  self.assertLess(rows.index('Add(TEXT("Wildwood")'),rows.index('HanamiPreview04Owner()?TEXT("Hanami")'))
  self.assertLess(rows.index('HanamiPreview04Owner()?TEXT("Hanami")'),rows.index('Add(TEXT("High Corrie")'))
  self.assertIn('!WildwoodStudio::HanamiYoshinoCommandScope()||!PC->CanExploreCove()',rows)
  self.assertIn('WildwoodStudio::HanamiLocalVisitOption()',rows)
  self.assertIn('TEXT("Enter Hanami")',rows)
 def test_narrow_fallback_no_label_shrink(self):
  source=(R/"WayfinderStyle.cpp").read_text(encoding="utf-8")
  self.assertIn('Page==EFieldPage::Valleys&&WildwoodStudio::HanamiPreview04Owner()&&Row.Label==TEXT("Hanami")',source)
  self.assertIn('Type(HanamiOwnerRow ? "Bold" : "Regular",MaterialRow ? 15 : 18)',source)
  self.assertIn('if (!MaterialRow&&!HanamiOwnerRow)',source)
  block=source.split('if(HanamiOwnerRow){',1)[1].split('const bool Section',1)[0]
  self.assertIn('SNew(SVerticalBox)',block)
  self.assertIn('AutoHeight()[Label]',block)
  self.assertIn('AutoHeight().Padding(0,2,0,0)[Value]',block)
  self.assertIn('ValueCell=SNullWidget::NullWidget;',block)
  self.assertNotIn('SScaleBox',block)
  # The card spread already uses a stacked unscaled label and descriptor.
  spread=(R/"WayfinderII/FieldSpread.inl").read_text(encoding="utf-8").split('if (Plate || Bank)',1)[1].split('else',1)[0]
  self.assertIn('SVerticalBox',spread);self.assertIn('AutoWrapText(true)',spread);self.assertNotIn('SScaleBox',spread)
 def test_existing_controls_and_row_action(self):
  source=(R/"WayfinderMenu.cpp").read_text(encoding="utf-8")
  self.assertIn('if (Rows[I].Execute) { FocusRow(I); break; }',source)
  self.assertIn('Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down || Key == EKeys::Tab) Step(1)',source)
  self.assertIn('Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom) Choose(Focus)',source)
  self.assertIn('auto Action = Rows[Index].Execute;\n    Action();',source)
if __name__=="__main__":unittest.main()
