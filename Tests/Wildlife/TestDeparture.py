"""Independent departure geometry and cadence check, plus optional editor log.
Pass the original Live133B Offers.csv or --log LOG --key KEY. No game launch.
"""
import argparse
import csv
import math
import re
from itertools import permutations
from pathlib import Path
import ShelterWalk as walk

require = walk.require
KEYS = {key for residents in walk.KEYS.values() for key in residents}


def gap(p, d):
    dd = sum(x*x for x in d)
    t = min(1., max(0., sum(x*y for x, y in zip(p, d))/dd)) if dd else 0.
    return math.dist(p, tuple(t*x for x in d))


def step(clock):
    t = min(1., max(0., (clock-.26)/.43))
    return -.52 + 1.07*t*t*(3.-2.*t)


def measured(row):
    x, y, u, v = (float(row[k]) for k in ('X', 'Y', 'OutX', 'OutY'))
    def point(a, b=0.):
        return x+u*a-v*b, y+v*a+u*b

    def delta(a, b):
        return tuple(i-j for i, j in zip(a, b))

    home, end = point(-.52), point(.55)
    lane = delta(end,home)
    count = 0
    for forward, side in ((7.92,0.),(8.45,0.),(8.85,0.),(.01,7.995),
                          (-8.513,0.),(-8.522,0.),(.03,-8.0001),(8.546,.13)):
        # Independent oracle in the signed basis. The lateral case is
        # outside the quiet radius at both ends but inside in between.
        feet = point(forward, side)
        minimum = math.hypot(max(0.,forward-.55,-.52-forward),side)
        require(abs(gap(delta(feet,home),lane)-minimum)<1.e-8, 'signed lane')
        if forward in (7.92,8.45,.01):
            require(math.dist(home,feet)>8.>minimum, 'legacy false opening')
        if forward == .01:
            require(math.dist(end,feet)>8., 'endpoint-only control')
        count += 1

    # People are sampled in the active pawn order, independently of cameras.
    # A newly possessed pawn must veto even if the previous one withdrew.
    people = (point(8.85),point(-10.),point(1.37,-8.5),point(8.5499))
    for visitors in permutations(people):
        for remove in (False,True):
            current = [p for p in visitors if not remove or p!=people[-1]]
            require(all(gap(delta(p,home),lane)>=8. for p in current)==remove,'possession')
            count += 1

    total = missed = 0
    max_late = 0.
    for rate in (20,24,29,30,37,45,50,59,60,72,90,120,144):
        # Compare steady starts with a late approaching walker. Vary speed
        # and first crossing relative to the end and to the 100 ms sense.
        for speed in (.86,1.37,2.73,4.51):
            for ms in (1,4,9,13,17,25,34,41,62,87,116):
                crossing = .69-ms*.001
                old_stop = new_stop = None
                sense = 0.
                before = 0.
                for i in range(math.ceil(.69*rate)+1):
                    now = i/rate
                    visitor = point(8.55+speed*(crossing-now))
                    old = point(step(now))
                    if now>=sense:
                        if now<.69 and math.dist(visitor,old)<8. and old_stop is None:
                            old_stop = now
                        sense = now+.1
                    accepted = point(step(before))
                    if new_stop is None and gap(delta(visitor,accepted),delta(end,accepted))<8.:
                        new_stop = (before,now)
                    before = now
                require(new_stop is not None, 'missed final tick')
                a,b = new_stop
                require(a-1.e-8<=crossing<=b+1.e-8 and b-a<=1./rate+1.e-8, 'stale feet')
                require(step(a)<.55 and math.dist(point(step(a)),end)>0.,'held at exit')
                total += 1
                if old_stop is None:
                    missed += 1
                    max_late = max(max_late,100*(.55-step(a)))
    return count,total,missed,max_late


def hold(trace, key, generation):
    turn, clear = [float(walk.only(
        rf'WILDS_WALK event={event} key={key} generation={generation} clock=([\d.]+) ', trace))
        for event in ('turn','clear')]
    detail = walk.only(rf'WILDS_EXIT_HOLD key={key} generation={generation} previous=([\d.]+) '
                       r'clock=([\d.]+) along=([-\d.]+) gap=([\d.]+) next=([\d.]+) '
                       r'held_cm=([\d.]+) visitors=(\d+)',trace)
    prev, now, along, distance, projected, held, visitors = map(float,detail)
    require(turn-.0006<=prev<now<clear-3.49 and abs(now-prev-1./24)<.00001
            and -.521<=along<.55 and 0.<=projected<=8. and projected<=distance
            and distance-projected<=.55-along+.001 and held<=.01 and visitors==1,
            'wrong guard, displacement or route time')
    require(trace.count(f'WILDS_EXIT_HOLD key={key} ')==1 and
            trace.index('WILDS_WALK event=turn ')<trace.index(f'WILDS_EXIT_HOLD key={key} ')<
            trace.index('WILDS_WALK event=interrupted ')<trace.index('WILDS_WALK event=clear '),
            'repeat interruption or wrong visit')


def fixture():
    line = ('WILDS_WALK event=turn key=7 generation=12 clock=1.000 \n'
            'WILDS_EXIT_HOLD key=7 generation=12 previous=1.125000 clock=1.166667 '
            'along=-0.52000 gap=8.99000 next=7.92000 held_cm=0.00000 visitors=1\n'
            'WILDS_WALK event=interrupted key=7 generation=12 clock=2.000 \n'
            'WILDS_WALK event=clear key=7 generation=12 clock=7.000 ')
    hold(line,7,12)
    bad = [line+line,line.replace('HOLD key=7','HOLD key=8')]
    for a,b in [('12 previous','11 previous'),('1.125000','1.090000'),('7.92000','8.01000'),
                ('7.92000','6.90000'),('held_cm=0','held_cm=1'),('visitors=1','visitors=0'),
                ('-0.52000','0.55000'),('7.000 ','3.000 ')]:
        bad.append(line.replace(a,b))
    for text in bad:
        try:
            hold(text,7,12)
        except ValueError:
            continue
        raise AssertionError('accepted bad observation')
    return len(bad)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('offers',type=Path,nargs='?')
    p.add_argument('--log',type=Path)
    p.add_argument('--key',type=int,default=2712963596)
    a=p.parse_args()
    if a.offers:
        with a.offers.open() as records:
            rows=[row for row in csv.DictReader(records) if int(row['Key']) in KEYS]
        require(len(rows)==4 and {int(row['Key']) for row in rows}==KEYS,'signed seats')
        results=[measured(r) for r in rows]
        n,total,missed,wide=zip(*results)
        print('PASS analytical',sum(n),'static and order',sum(total),'approaches',
              sum(missed),'legacy misses','max extra cm %.3f'%max(wide),fixture(),'bad log controls')
    elif a.log:
        text=a.log.read_text(errors='replace')
        require(a.key in walk.KEYS['Wildwood'],'live route scope')
        walk.verify(text,'Wildwood',a.key,'Interrupt')
        trial=text.split('VALLEY_GENESIS recipe=8')[1]
        generation=walk.only(rf'WILDS_WALK start={a.key} mode=Interrupt generation=(\d+) ',trial)
        hold(trial,a.key,generation)
        print('PASS editor visit',a.key,generation)
    else:
        p.error('expected Live133B/Offers.csv or --log')
