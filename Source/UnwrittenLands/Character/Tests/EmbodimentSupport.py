"""Measure short toe trajectories on the isolated sprint course.

Use the movement component's confirmed contact count and collision point to
select one ball joint. Track its drift relative to its initial position in
the tangent plane. Report partial samples separately. No pose writes.
"""
import math


def dot(a, b):
    return sum(x*y for x, y in zip(a,b))


def delta(a, b):
    return tuple(x-y for x, y in zip(a,b))


def tangential_distance(v, n):
    return math.sqrt(max(0., dot(v,v)-dot(v,n)**2))


class Supports:
    """Only for static collision. A moving platform needs support-relative positions."""
    def __init__(self):
        self.active = None
        self.accepted = []
        self.short = 0
        self.unresolved = 0
        self.count = 0

    def close(self):
        if self.active:
            self.short += 1
            self.active = None

    def sample(self, now, count, toes, point, normal):
        assert all(math.isfinite(v) for p in (*toes,point,normal) for v in p)
        assert math.isfinite(now) and count >= self.count
        if count != self.count:
            self.close()
            difference, self.count = count-self.count, count
            # LastSupport carries one ray hit. Never guess if two arrive in
            # one frame, the sockets are ambiguous or a view changed pose.
            matches = [i for i, q in enumerate(toes) if math.dist(q[:2],point[:2]) < 2.]
            if (difference != 1 or len(matches) != 1 or abs(dot(normal,normal)-1.) > .001
                    or normal[2] < .5):
                self.unresolved += difference
                return
            which = matches[0]
            if not -6. <= dot(delta(toes[which],point),normal) <= 9.:
                self.unresolved += 1
                return
            self.prev = (0.,0.,0.)
            self.active = now, now, which, toes[which], point, normal, 0.
            return
        if not self.active:
            return
        start, last, which, toe, origin, n, peak = self.active
        step = now-last
        height = dot(delta(toes[which],origin),n)
        if not 0. < step < .035 or not -6. <= height <= 9.:
            self.close()
            return
        movement = delta(toes[which],toe)
        # Interpolate the last interval to end each retained observation
        # at exactly 50 ms, including when a frame straddles that boundary.
        if now-start >= .05-1.e-5:
            fraction = min(1., max(0., (start+.05-last)/step))
            blend = tuple(a+(b-a)*fraction for a,b in zip(self.prev,movement))
            peak = max(peak,tangential_distance(blend,n))
            self.accepted.append((which,peak))
            self.active = None
            return
        self.prev = movement
        self.active = start, now, which, toe, origin, n, max(peak,tangential_distance(movement,n))


if __name__ == "__main__":
    def trial(hz, slope=False):
        n = (0.,-.6,.8) if slope else (0.,0.,1.)
        p = Supports()
        for i in range(math.ceil(hz*.05)+1):
            t = i/hz
            # 100 cm/s along the surface plus 20 cm/s out of it.
            q = (t*100.,(4.+20.*t)*n[1],(4.+20.*t)*n[2])
            p.sample(t,1,[q,(52.,0.,3.)],(0.,q[1],0.) if not i else (0.,0.,0.),n)
        assert len(p.accepted)==1 and abs(p.accepted[0][1]-5.)<.0001, p.accepted
    for hz in (30,45,60,90,120,144):
        for slope in (False,True):
            trial(hz,slope)
    toe = [(0.,0.,4.), (50.,0.,6.)]
    p = Supports()
    def check(t, count, pairs):
        p.sample(t,count,pairs,(0.,0.,0.),(0.,0.,1.))
    check(0.,1,toe)
    check(.02,1,[(0.,0.,13.),toe[1]])
    check(.03,2,toe)
    check(.09,2,toe)
    check(.10,4,toe)
    check(.11,5,[toe[0],toe[0]])
    check(.12,6,toe)
    p.close()
    assert p.short==3 and p.unresolved==3 and not p.accepted
    check(.20,7,toe)
    check(.22,7,[(0.,0.,5.),toe[1]])
    check(.24,7,[(0.,0.,7.),toe[1]])
    check(.26,7,[(0.,0.,6.),toe[1]])
    assert p.accepted==[(0,0.)]
    check(.28,8,[toe[1],toe[0]])
    check(.30,8,[toe[1],(7.,0.,4.)])
    check(.32,8,[toe[1],toe[0]])
    check(.34,8,[toe[1],toe[0]])
    assert p.accepted[-1]==(1,7.)
    print("PASS vertical motion, reverse slide, 12 fixed-rate tracks, lift, discontinuity, ambiguity, duplicate and reset")
