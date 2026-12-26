"""Source-only regression for actual d613 compiler failures, not native qualification."""
import unittest,re,subprocess
from pathlib import Path
R=Path(__file__).resolve().parents[2]
def read(rel):return (R/rel).read_text(encoding='utf8')
class ActualCompileSource(unittest.TestCase):
 def test_no_literal_newline_in_changed_native_source(self):
  files=subprocess.check_output(['git','-C',str(R),'diff','--name-only','94d52a0a','HEAD'],text=True).splitlines()
  for rel in files:
   if Path(rel).suffix not in ('.h','.cpp','.inl'):continue
   source=read(rel)
   stripped=re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'',lambda m:' '*len(m.group()),source,flags=re.S)
   self.assertNotIn(chr(92)+'n',stripped,rel)
 def test_existing_tile_function_declared_prior_to_hummock_route(self):
  source=read('Source/UnwrittenLands/WildwoodStudio/StudioWorld.cpp')
  self.assertLess(source.index('FIntPoint TileAt(const FVector2D& P);'),source.index('bool FindHummockNativeRoute('))
  self.assertEqual(source.count('FIntPoint TileAt(const FVector2D& P){'),1)
 def test_eye_pair_log_branches_are_scoped(self):
  source=read('Source/UnwrittenLands/UI/WayfinderStudioCoverageReview.cpp')
  for marker in ('AUTO_CLIMATE','AUTO_SHOT'):
   self.assertIn('if(Pair&&AutoEye){UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_EYE_PAIR_'+marker,source)
  self.assertIn('else {UE_LOG(LogTemp,Display,TEXT("STUDIO_HANAMI_PREVIEW02_OPTICAL_CLIMATE',source)
  self.assertIn('else {UE_LOG(LogTemp,Display,TEXT("STUDIO_MIXED_WALK_SHOT',source)
if __name__=='__main__':unittest.main()
