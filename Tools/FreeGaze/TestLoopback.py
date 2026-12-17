"""Synthetic log rejection checks only."""
import unittest
from Loopback import verify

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
