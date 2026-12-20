"""Exercise the frame join independently of the Unreal landing verdict."""
import unittest

from ReelWalk import EDGE_SHOTS, check_edge, route


def log(end=1412,offset=1):
    events={1395:"REEL_HANDOFF clear=1",end:"REEL_STEP finished=1",
            1426:"REEL_READ grounded=1 deck=1 claimed=0"}
    lines=[]
    for f in sorted(set(EDGE_SHOTS)|events.keys()):
        prefix=f"[stamp][{(f+offset)%1000:3}]"
        if f in EDGE_SHOTS:
            lines.append(f'{prefix}LogCsvProfiler: Display: CSVEvent "CsvExecCommand : Shot ShowUI" [Frame {f}]')
        if f in events:
            lines.append(f'{prefix}LogTemp: Display: {events[f]}')
    return "\n".join(lines)


class Edge(unittest.TestCase):
    def test_routes(self):
        for third in (True,False):
            for landing in (True,False):
                control=route(third=third,landing=landing).split(",")
                trial=route(third=third,landing=landing,edge=True).split(",")
                self.assertEqual([s for s in control if ":Shot" not in s],
                                 [s for s in trial if ":Shot" not in s])
                for frame in EDGE_SHOTS:
                    self.assertEqual(trial.count(f"{frame}:Shot ShowUI"),1)
        for args in (dict(low=True),dict(recall=True)):
            with self.assertRaises(ValueError):
                route(edge=True,**args)

    def test_release_windows(self):
        for third in (False, True):
            early=route(third=third,hold=True)
            late=route(third=third,hold=True,through=True)
            self.assertEqual(early.count("1294:Genesis.BookRoute HookPierKeyStepUp"),1)
            self.assertEqual(early.replace("1294:","1300:"),late)
        with self.assertRaises(ValueError):
            route(through=True)

    def test_finish(self):
        for offset in (1,590,605,900):
            for f in range(1409,1415):
                self.assertEqual(check_edge(log(f,offset)),(1395,f))

    def test_refusals(self):
        base=log()
        self.assertEqual(EDGE_SHOTS,(*range(1394,1415),1426))
        for bad in (log(1408),log(1415),base+base,
                    base.replace("Frame 1403","Frame 1503"),
                    base.replace("Frame 1413","Frame 1414"),
                    base.replace("Frame 1414","Frame 1415"),
                    base.replace("[413]LogTemp","[431]LogTemp"),
                    base.replace("deck=1","deck=0"),
                    base.replace("finished=1","finished=0"),
                    base.replace("clear=1","clear=0")):
            with self.assertRaises((AssertionError,ValueError)):
                check_edge(bad)


if __name__=="__main__":
    unittest.main()
