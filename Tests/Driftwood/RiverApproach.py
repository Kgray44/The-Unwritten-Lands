"""Additional Windward on-foot checks for the unattended Development Editor take."""
import argparse
import math
import re
from pathlib import Path

from RiverReview import need, point, review


def walk(log):
    command, = re.findall(r"LogInit: Command Line: (.+)", log)
    args = set(command.lower().split())
    need({"-riverapproach","-renderoffscreen","-unattended","-savetouserdir","-fps=24",
          "-deterministic","-wayfinderskipfront"} <= args, "wrong review mode")
    before, boarded = log.split("DRIFT board ")
    seated, after = boarded.split("DRIFT leave ")
    bank, = re.findall(r"DRIFT walk .*?bank_cm=(\S+)", before)
    xy = point(bank)[:2]
    rx = re.compile(r"RIVER_STEP i=(\d+) cm=(\S+) bank=(\S+) active=1 ready=(\d) ground=(\d) seat=(-?\d+)")
    rows = rx.findall(before)
    need(len(rows) >= 15 and rows[0][0]=="49" and rows[-1][3]=="1", "missing approach or boarding clearance")
    prev = (0., 0.)
    for idx, (step, pos, gap, _, grounded, seat) in enumerate(rows):
        p = point(pos)[:2]
        need(int(step)==49+idx*48 and (grounded,seat)==("1","-1"), "missing grounded walker")
        need(abs(math.dist(xy,p)-float(gap)) < .25, "wrong landing")
        need(math.dist(p,prev) <= (900 if idx else 1), "discontinuous approach")
        prev = p
    need(math.dist(prev,xy)<15 and math.hypot(*xy)>11000, "did not reach the bank from spawn")
    need(all(r[-1]=="0" and r[-2]=="0" for r in rx.findall(seated)) and len(rx.findall(seated))>=8,
         "missing continuous seat")
    need(any(r[-1]=="-1" and r[-2]=="1" and float(r[2])<=350 for r in rx.findall(after)), "missing return footing")
    return dict(grounded_samples=len(rows), approach_m=round(math.hypot(*xy)*.01,2), **review(log))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    print(walk(parser.parse_args().log.read_text(encoding="utf-8-sig",errors="replace")))
