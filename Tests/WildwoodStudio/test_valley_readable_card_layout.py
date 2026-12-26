import unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[2]
class ValleyReadableCards(unittest.TestCase):
 def test_valley_titles_and_subtitles_have_independent_width(self):
  p=ROOT/'Source/UnwrittenLands/UI/WayfinderII/FieldSpread.inl';s=p.read_text()
  block=s[s.index('        if (Plate || Bank)'):s.index('        else\n        {',s.index('        if (Plate || Bank)'))]
  self.assertIn('SNew(SVerticalBox)',block)
  self.assertIn('SAssignNew(Names[I],STextBlock)',block)
  self.assertIn('FMath::Max(15,',block);self.assertIn('FMath::Max(11,',block)
  self.assertEqual(block.count('.AutoWrapText(true)'),2);self.assertNotIn('SScaleBox',block)
  self.assertIn('HeightOverride(72)[ Button(I) ]',s)
 def test_original_destination_geometry_and_input_route_unchanged(self):
  s=(ROOT/'Source/UnwrittenLands/UI/WayfinderII/FieldSpread.inl').read_text()
  self.assertIn('for (int I=1;I<=9;++I) Grid->AddSlot((I-1)/3,(I-1)%3)[ Button(I) ]',s)
  self.assertIn('for (int I=10;I<Rows.Num();++I)',s)
  self.assertIn('if (Generation==Version) Choose(I)',s)
  self.assertIn('!FSlateApplication::Get().GetCursorPos().Equals(OpenCursor,1.)',s)
  self.assertIn('Slots.Add(Window);',s)
if __name__=='__main__':unittest.main()
