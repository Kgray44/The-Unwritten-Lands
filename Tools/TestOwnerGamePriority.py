import sys,unittest,tempfile
from pathlib import Path
from unittest.mock import patch,Mock
import Package as P
class GamePriority(unittest.TestCase):
 def test_owner_gaming_mode_is_sticky_even_without_a_game_process(self):
  with tempfile.TemporaryDirectory() as d,patch.object(P,'ROOT',Path(d)),patch.object(P.psutil,'process_iter',return_value=[]) as processes:
   marker=Path(d)/'gaming-mode.gate';marker.write_text('owner mode')
   self.assertTrue(P.playing());processes.assert_not_called()
   marker.unlink()
   self.assertFalse(P.playing());processes.assert_called_once()
 def test_bf6_is_a_real_player_session(self):
  with tempfile.TemporaryDirectory() as d,patch.object(P,'ROOT',Path(d)),patch.object(P.psutil,'process_iter',return_value=[Mock(info={'name':'bf6.exe'})]):
   self.assertTrue(P.playing())
 def test_editor_receives_native_yield_key_only_for_private_offscreen(self):
  with tempfile.TemporaryDirectory() as d,patch.object(P,'ROOT',Path(d)):
   signal=Path(d)/'Evidence'/'review.yield'
   argv=['UnrealEditor.exe','-game','-unattended','-RenderOffscreen','-WaymarkTest']
   env={'UNWRITTEN_SMOKE_SIGNAL':str(signal)}
   self.assertEqual(P.editor_yield_env(argv,env)['UNWRITTEN_REVIEW_YIELD'],str(signal.resolve()))
   self.assertNotIn('UNWRITTEN_REVIEW_YIELD',P.editor_yield_env(['UnrealEditor.exe','-unattended'],env))
   with self.assertRaises(RuntimeError):P.editor_yield_env(argv,{'UNWRITTEN_SMOKE_SIGNAL':str(Path(d)/'bad.yield')})
