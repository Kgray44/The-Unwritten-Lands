"""Mock-only gaming admission and owned cooperative yield tests."""
import contextlib
import sys
import unittest
from pathlib import Path
from tempfile import TemporaryDirectory
from unittest.mock import Mock,patch

@unittest.skipUnless(sys.platform=="win32","Windows lease implementation")
class GamingGate(unittest.TestCase):
 def test_existing_gate_blocks_before_reservation_or_process(self):
  import UnrealLease as lease
  import FoundryNative as native
  with TemporaryDirectory()as folder,patch.object(lease.host,'ROOT',Path(folder)),patch.object(lease,'reserve')as reserve,patch.object(lease.sp,'Popen')as spawn:
   gate=Path(folder)/'gaming-mode.gate';gate.touch()
   self.assertTrue(lease.gaming_requested());self.assertTrue(lease.busy());self.assertTrue(native.busy())
   self.assertEqual(lease.run('core','fixture',1<<20,1<<20,['never']),75)
   self.assertEqual(native.launch('invalid','invalid','invalid','Write',[]),75)
   reserve.assert_not_called();spawn.assert_not_called()
   self.assertEqual(list(Path(folder).iterdir()),[gate])
 def test_unreadable_gate_is_not_admitted(self):
  import UnrealLease as lease
  with patch.object(Path,'lstat',side_effect=PermissionError('mock')):
   self.assertTrue(lease.gaming_requested())
 def test_mid_phase_gate_cooperative_signal_and_retained_receipt(self):
  import UnrealLease as lease
  with TemporaryDirectory()as folder:
   root=Path(folder);gate=root/'gaming-mode.gate';child=Mock(pid=42,returncode=0)
   manager=Mock();manager.__enter__=Mock(return_value=child);manager.__exit__=Mock(return_value=False)
   def phase(c,check,signal,renew):
    self.assertIs(c,child);self.assertFalse(check());gate.touch();self.assertTrue(check())
    signal();self.assertTrue(check());return 75,True
   with patch.multiple(lease.host,ROOT=root,LOG=root),patch.object(lease.host,'lock',side_effect=lambda _:contextlib.nullcontext()),patch.object(lease.host,'playing',return_value=False),patch.object(lease,'reserve'),patch.object(lease,'busy',return_value=False),patch.object(lease.sp,'check_output',return_value='a'*40),patch.object(lease.sp,'Popen',return_value=manager),patch.object(lease,'wait_for_phase',side_effect=phase):
    self.assertEqual(lease.run('core','fixture',1<<20,1<<20,['owned-mock']),75)
   receipt,=root.glob('window-*.json');v=lease.host.load(receipt);self.assertTrue(v['gamingRequested']);self.assertTrue(v['contended']);self.assertEqual(v['code'],75)
   signal=lease.host.load(receipt.with_suffix('.yield'));self.assertTrue(signal['yieldRequested']);self.assertTrue(signal['gamingRequested'])
   child.terminate.assert_not_called();child.kill.assert_not_called()
 def test_explicit_external_session_is_independent_of_gate(self):
  import UnrealLease as lease
  with TemporaryDirectory()as folder,patch.object(lease.host,"ROOT",Path(folder)),patch.object(lease,"reserve")as reserve,patch.object(lease.sp,"Popen")as spawn:
   self.assertFalse(lease.gaming_requested())
   self.assertEqual(lease.run("core","fixture",1<<20,1<<20,["never"],extra_owner=lambda:True),75)
   reserve.assert_not_called();spawn.assert_not_called()
if __name__=='__main__':unittest.main()
