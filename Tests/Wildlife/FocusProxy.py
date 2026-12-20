"""Analytic focus check against the same transform used by the submitted shape."""
import math


def fade(fraction):
    x = min(1., max(0., (fraction-.81)/.19))
    return 1.-x*x*(3.-2.*x)


def zrot(p, yaw):
    x, y, z = p
    c, s = math.cos(yaw), math.sin(yaw)
    return x*c-y*s, x*s+y*c, z


def plus(a, b, scale=1.):
    return tuple(x+scale*y for x, y in zip(a, b))


def projected(pos, contact_offset, yaw, root, tail, radius, valid=True, glow=1., emitted=True, native=False):
    if not (valid and tail > .5 and glow > .12 and (emitted or native)):
        return None
    before = zrot(plus(pos, root, -1.), -yaw)
    displayed = plus(before, zrot(contact_offset, -yaw), 1.-tail)
    return plus(root, zrot(displayed, yaw)), tail*radius


if __name__ == '__main__':
    pos, root = (15198., -5673., 312.), (15344., -5402., 144.)
    cases = 0
    for ratio in (.1, .81, .88, .90, .904, .905, .95, 1.):
        t = fade(ratio)
        for yaw in (0., .71, -1.9):
            for delta, radius in [((0., 0., -74.*size), 49.6*size) for size in (1., .93, .76)] + [
                ((3.84, -5.12, 0.), 9.92), ((0., 0., -6.4), 9.92), ((0., 0., 0.), 16.74)]:
                got = projected(pos, delta, yaw, root, t, radius)
                assert (got is not None) == (t > .5)
                if got:
                    assert math.dist(plus(pos, delta, 1.-t), got[0]) < 1.e-8
                    assert abs(got[1]/radius-t) < 1.e-8
                cases += 1
    sample = pos, (0., 0., -74.), 0., root, 1., 49.6
    assert not projected(*sample, emitted=False)
    assert not projected(*sample, valid=False)
    assert not projected(*sample, glow=.12)
    assert projected(*sample, emitted=False, native=True) == (pos, 49.6)
    t = fade(.90)
    print('PASS', cases, 'frames, boundary and exclusions, 90% old miss cm', 74.*(1.-t),
          'new adult radius cm', 49.6*t)
