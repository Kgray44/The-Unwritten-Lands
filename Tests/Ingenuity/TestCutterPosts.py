"""Synthetic post wiring receipts, including a rejected confirmation after a turn."""
import re
import unittest
from Cutter169 import route, verify


def recording():
    def receipt(label, data):
        return label + " " + " ".join(f"{key}={value}" for key,value in data.items())

    tool, wire = 89, 13
    original = dict(a=7, pinA=1, b=9, pinB=0)
    empty = dict(a=0, pinA=0, b=0, pinB=0)
    pair = [dict(slot=0, id=52, metres=.64, stud=7, **dict(original,b=0)),
            dict(slot=1, id=53, metres=.41, stud=9, **dict(original,a=0,pinA=0))]
    log = []
    picks = iter((None,None,None,0,1,1,0,1,0))
    n = 0
    for command in route("jumper").split(","):
        frame, action = command.split(":",1)
        log.append(f'CsvExecCommand : {action}" [Frame {frame}]')
        if action.endswith(" BenchSnipRead"):
            chosen = next(picks)
            direct = chosen is None
            pieces = [] if direct else pair[:1] if n == 8 else pair
            target = dict(id=(1<<61)|wire, metres=1.05) if direct else pieces[chosen]
            log.append(receipt("SNIP_VIEW",dict(tool=tool, ticket=n+101, revision=8,
                id=target["id"], metres=target["metres"], quoted=int(n in (1,5,7)),
                clips=0, core=1, runs=len(pieces), wires=int(direct), jumper=wire if direct else 0,
                direct=105 if direct else 0, **(original if direct else empty))))
            log.extend(receipt("SNIP_PIECE",dict(p,revision=8,clips=0,count=1,area0=.86)) for p in pieces)
            n += 1
        if action.startswith("Genesis.BookRoute Bench"):
            log.append(f"BENCH_REVIEW command={action.split()[1]} accepted=1")
    return "\n".join(log+["LogExit: Exiting."])


class TestPosts(unittest.TestCase):
    def test_cut(self):
        self.assertEqual(verify(recording(),"jumper"),(1.05,.41,.64))

    def test_refuse(self):
        text = recording()
        # Change the entire history of an end to catch consistent but wrong wiring.
        for old,new in (("stud=7 a=7","stud=7 a=8"),("stud=7 a=7 pinA=1","stud=7 a=7 pinA=0"),
                        ("stud=9 a=0","stud=9 a=7"),("stud=9","stud=10"),
                        ("a=0 pinA=0 b=9 pinB=0","a=0 pinA=0 b=9 pinB=1"),
                        ("ticket=107","ticket=106"),("metres=0.64","metres=0.65"),
                        ("direct=105","direct=106"),("quoted=1","quoted=0"),
                        ("slot=1 id=53","slot=1 id=52"),("wires=0","wires=1")):
            with self.subTest(old=old):
                self.assertIn(old,text)
                with self.assertRaises(ValueError):
                    verify(text.replace(old,new),"jumper")
        with self.assertRaises(ValueError):
            verify(re.sub(r" stud=\d+","",text),"jumper")


if __name__=="__main__":
    unittest.main()
