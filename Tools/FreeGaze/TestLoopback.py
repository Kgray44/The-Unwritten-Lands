"""Synthetic log rejection checks only."""
import unittest
from Loopback import verify, authorized, shutdown, pair_finished
from unittest.mock import Mock
import subprocess

TOKEN = "a6"*16


def session(host):
    role = "host" if host else "peer"
    prefix = ("LogInit: Command Line: -game -unattended -nullrhi -FreeGaze -GazeLoopback "
              "-WaymarkTest -multihome=127.0.0.1 -GazeRun="+TOKEN)
    if host:
        prefix += " -GazeHost\nGENESIS_JOIN matched revision=5 digest=84252641"
    prefix += "\nGAZE_LOOP_JOIN digest=84252641 revision=5 world="+"aa"*16+"\n"
    angles = [90,90,36,36,82,90] if host else [90,71,71,90,44,90]
    for i, fov in enumerate(angles):
        first = int(i in ((3,4) if host else (1,2)))
        prefix += (f"GAZE_LOOP_VIEW stage={i} first={first} fov={fov}.00 radius={331 if fov==90 else 71}.00 "
                   f"side={22 if host else -22}.00 clothes=1 ready=1\n")
    return prefix+f"GAZE_LOOP PASS role={role} stage=5 detail=restored\nLog file closed,\n"


class Evidence(unittest.TestCase):
    def test_host_exits_first(self):
        from unittest.mock import MagicMock
        folder=MagicMock()
        folder.__truediv__.return_value.is_file.return_value=True
        host,peer=Mock(),Mock()
        host.poll.return_value=0
        peer.poll.side_effect=[None,0]
        self.assertFalse(pair_finished(folder,[host,peer]))
        self.assertTrue(pair_finished(folder,[host,peer]))
        self.assertEqual(peer.poll.call_count,2)
        peer.poll.side_effect=[None,1]
        folder.__truediv__.return_value.is_file.return_value=False
        self.assertTrue(pair_finished(folder,[host,peer]))
        host.poll.return_value=None
        self.assertTrue(pair_finished(folder,[host,peer]))

    def test_host_waits_for_clean_peer_exit(self):
        from unittest.mock import MagicMock
        folder=MagicMock()
        gate=folder.__truediv__.return_value
        gate.is_file.return_value=True
        gate.exists.return_value=False
        host,peer=Mock(),Mock()
        host.poll.return_value=None
        peer.poll.side_effect=[None,1,0]
        self.assertFalse(pair_finished(folder,[host,peer]))
        self.assertTrue(pair_finished(folder,[host,peer]))
        gate.touch.assert_not_called()
        self.assertFalse(pair_finished(folder,[host,peer]))
        folder.__truediv__.assert_called_with("peer-closed")
        gate.touch.assert_called_once_with()

    def test_receipt(self):
        live = dict(outcome="running",owner="freegaze",pid=12,child=81,heartbeat=100.,expires=250.)
        self.assertTrue(authorized(live,81,12,101.))
        for change in (dict(outcome="starting"),dict(outcome="released"),dict(owner="core"),
                       dict(pid=14),dict(child=82),dict(heartbeat=102.),dict(expires=101.)):
            self.assertFalse(authorized({**live,**change},81,12,101.))

    def test_stop_failure_retains_children(self):
        a, b = Mock(pid=61), Mock(pid=62)
        a.wait.side_effect = [subprocess.TimeoutExpired("fixture",20),0]
        stop = Mock()
        stop.touch.side_effect = OSError("fixture")
        from unittest.mock import MagicMock, patch
        folder = MagicMock()
        folder.__truediv__.return_value = stop
        with patch("builtins.print"), self.assertRaises(OSError):
            shutdown(folder,[a,b])
        self.assertEqual(a.wait.call_count,2)
        b.wait.assert_called_once_with(timeout=20)

    def test_both(self):
        self.assertEqual(verify(session(True),session(False),TOKEN),("84252641","5"))

    def test_wrong_view(self):
        peer = session(False)
        for original, bad in (("71.00 radius","82.00 radius"), ("first=1","first=0"),
                              ("-22.00","22.00"), ("ready=1","ready=0"),
                              ("clothes=1","clothes=0"), ("stage=2","stage=3"),
                              ("radius=331","radius=42"), ("radius=71","radius=341")):
            with self.subTest(original=original), self.assertRaises(ValueError):
                verify(session(True),peer.replace(original,bad,1),TOKEN)

    def test_wrong_session(self):
        host, peer = session(True), session(False)
        for wrong in (host.replace("84252641","84252640",1), host.replace("aa"*16,"11"*16),
                      host.replace("-nullrhi",""),host.replace(TOKEN,"ab"*16),host+host,
                      host.replace("Log file closed,",""),host+"GAZE_LOOP FAIL",peer):
            with self.assertRaises(ValueError):
                verify(wrong,peer,TOKEN)


if __name__=="__main__":
    unittest.main()
