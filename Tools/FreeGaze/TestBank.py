"""Offline rejection checks only. Rendering and visibility require the three UE legs."""
import unittest
from BankReport import compare


def sample(first,variant,enabled,hold=False):
    size=144 if hold else 96
    count=196 if hold else 148
    flags="-GazeBank -GazeFilm -FreeGaze -fps=24 -Deterministic -benchmark"
    if variant:
        flags+=" -GazeFirTest -GazeReadFir"
    if enabled:
        flags+=" -GazeSightline"
    if hold:
        flags+=" -GazeBankHold"
    lines=["LogInit: Command Line: "+flags, "GENESIS_ISLAND digest=84a44bd3"]
    if variant:
        lines.append(f"GAZE_SIGHT bound enabled={int(enabled)} wind=island")
    for i in range(count):
        yaw=105 if i==123 and hold else -105 if i==153 and hold else 0
        pose="0 0 0" if i<87 else "-584.327 -1309.293 1023.8"
        if not hold and i>106:
            pose="-584.327 -1697.608 968.995"
        lines.append(f"GAZE_BANK_POSE {i} {pose} 0 15 10 44 0 {yaw} 0 90")
        if i in range(48,size+48):
            lines.append(f'Tracing Screenshot "ScreenShot{first+i-48:05d}" taken with size: 1014 x 550')
    if variant:
        lines.append(f"GAZE_SIGHT restored active={count if enabled else 0} maxError=0.00013")
    lines.extend([f"GAZE_BANK PASS hold={int(hold)} variant={int(variant)} frame={count-1} shots={size}",
                  "Log file closed,"])
    return "\n".join(lines)


class Crossing(unittest.TestCase):
    def test_routes(self):
        for hold in [False,True]:
            old=sample(0,False,False,hold)
            off=sample(200,True,False,hold)
            on=sample(400,True,True,hold)
            self.assertEqual(compare(old,off,on,hold)["near"],[39,239,439])
            for bad in [off,on.replace("enabled=1","enabled=0"),on.replace("wind=island","wind=test"),
                        on.replace("0.00013","0.03"),on.replace("1014 x","1000 x"),
                        on.replace("0 15 10 44","0 15 10 45",1),
                        on.replace("84a44bd3","ffffffff"),on.replace("ScreenShot00400","ScreenShot00401"),
                        on.replace("Log file closed,","")]:
                with self.assertRaises(ValueError):
                    compare(old,off,bad,hold)
