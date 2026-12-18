"""Negative checks for sampled recordings. Fixtures are never game evidence."""
import unittest
from PhotoWalkReport import inspect


def fixture():
    lines=["-GazeFilm20 -FieldLatency","GENESIS_ISLAND digest=84a44bd3"]
    index=0
    for i in range(768):
        if i in (0,60,119,172,265,316,379,452,492,548,608,678,758):
            phase=4 if 452<=i<=548 else 2 if i in (379,608) else 0
            eye=int(i in (172,265))
            lines.append(f"GAZE_WALK sample={i} phase={phase} first={eye} "
                         f"gap={70 if eye or phase==4 else 330} fov={39.598 if phase==4 else 90} "
                         f"orbit={71 if i==60 else 0} heading=0 prints={int(i>=548)}")
        if 385<=i<=452:
            lines.append(f"GAZE_FINDER sample={i} phase={2 if i<=410 else 4}")
        if i==500 or (i<492 and i%3==0) or (548<=i<764 and (i-548)%3==0):
            lines.append(f'Tracing Screenshot "ScreenShot{index:05d}" taken with size: 1014 x 550')
            index+=1
        if i==515:
            lines.append("FIELD_PRINT ok=1 size=1014x550")
    return "\n".join(lines+["GAZE_HUMAN PASS frame=767 shots=236","Log file closed,"])


class PhotoWalk(unittest.TestCase):
    def test_input_and_shutter(self):
        log=fixture()
        samples,pictures=inspect(log,True)
        self.assertEqual((len(samples),len(pictures),pictures[164][0]),(13,237,"00164"))
        for a,b in (("phase=4","phase=2"),("heading=0","heading=8"),("sample=385","sample=389"),
                    ("orbit=71","orbit=0"),("FIELD_PRINT ok=1","FIELD_PRINT ok=0"),
                    ("ScreenShot00162","Missing"),("sample=548 phase","sample=550 phase"),
                    ("-FieldLatency","FIELD_RELEASE reason=timeout -FieldLatency"),
                    ("-GazeFilm20","-GazeFilm"),("shots=236","shots=708")):
            with self.subTest(field=a),self.assertRaises(ValueError):
                inspect(log.replace(a,b),True)
