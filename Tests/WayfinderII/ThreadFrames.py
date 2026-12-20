"""Measure persistent streaks in the six fixed views of each fall."""
import argparse
import math
from pathlib import Path

from CrestFrames import AREAS, bursts, stats
from CragWalk import records, parse
from PlungeWalk import jets, crest, breakup


def lines(frames, box):
    # Match column profiles after removing the slow lighting gradient.
    # Allow coherent sloped streaks too. The best match at each row is
    # deliberately generous to a curved sheet. Lower need not mean better.
    import numpy as np
    x, y, r, b = box
    z = frames[:, y:b, x:r].astype(float) @ np.array([.2126, .7152, .0722])
    band = z[:, :, 6:-6] - .5*(z[:, :, :-12]+z[:, :, 12:])
    def unit(a):
        a = a - a.mean(axis=-1, keepdims=True)
        d = np.linalg.norm(a, axis=-1, keepdims=True)
        return a/np.maximum(d, .00001)
    def match(dy):
        pad = (dy+3)//4
        width = band.shape[2]-2*pad
        a = unit(band[:, :-dy, pad:pad+width])
        scores = [(a*unit(band[:, dy:, i:i+width])).sum(axis=-1) for i in range(2*pad+1)]
        return np.median(np.max(scores, axis=0))
    return (match(32), match(48), np.mean(abs(np.diff(z, axis=0))), np.mean(abs(band)), z.mean())


def probes(text, pose):
    # Three samples around the known pale speck on 17437. This concerns
    # submitted sections only. Neither ray hits nor alpha imply final colour.
    data = records(text, 'LIP')
    assert len(data) == 27
    key = [(t, x, y) for t in (4,13,18) for y in (66,73,81) for x in (206,217,228)]
    times, hits = [], {}
    for expected, line in zip(key, data, strict=True):
        row, actual = line.split(' position=')
        assert actual == pose
        fields = parse(row)
        assert expected == tuple(int(fields[k]) for k in ('tick','x','y'))
        veil, water, rock, alpha, v, seconds = (float(fields[k]) for k in
            ('veil','water','rock','alpha','row','time'))
        assert 0 < veil < 10000 and 0 <= v <= 24 and 0 <= alpha <= 255
        assert all(d == -1 or 0 < d < 100000 for d in (water, rock))
        hits[expected]=(water,rock,veil,alpha,seconds)
        if expected[1:] == (217,73):
            print('Centre ray', expected[0], 'row', v, 'alpha', alpha,
                  'sheet, river and rock cm', veil, water, rock)
            times.append(seconds)
        assert math.isfinite(seconds)
    assert all(abs(24*(b-a)-n) < .01 for a,b,n in zip(times, times[1:], (9,5)))
    assert all(hits[t,x,y][4] == hits[t,217,73][4] for t,x,y in key)
    return hits


def paired_probes(before, after, pose):
    a,b = probes(before,pose),probes(after,pose)
    for key in a:
        # At a fixed pose the static rock and water must not move.
        # A changing sheet can legitimately strike a ray at a new depth.
        assert a[key][:2]==b[key][:2], (key,a[key],b[key])
    print('Same river and rock distances on',len(a),'rays. Maximum sheet distance difference cm',
          max(abs(a[k][2]-b[k][2]) for k in a))


def threads(text):
    rows = [parse(r) for r in records(text, 'THREADS')]
    assert [int(r['seed']) for r in rows] == list(AREAS)
    for r in rows:
        thin, dense, moving = (int(r[k]) for k in ('thin','dense','changed'))
        assert 0 < thin and 0 < dense and thin+dense <= 48*53
        assert 0 < moving <= 47*53


def compare(before, after):
    print('32px and 48px row match, motion, local contrast, brightness')
    for a, b in zip(before, after, strict=True):
        assert a[:2] == b[:2]
        seed = a[0]
        lip, body, pool = AREAS[seed]
        for name, method, region in [('sheet', lines, body), ('crest', stats, lip), ('impact', stats, pool)]:
            first, second = (method(t[2], region) for t in (a,b))
            assert all(math.isfinite(v) for v in first+second)
            print(seed, name, ' '.join(f'{x:.3f}->{y:.3f}' for x,y in zip(first, second)))
    return b[1]


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    for key in ('reference','before','trial','after'):
        p.add_argument(key,type=Path)
    p.add_argument('--control',action='store_true',help='two 165 controls, no new treatment')
    p.add_argument('--lip',action='store_true',help='require the optional 17437 registered mesh probes')
    args = p.parse_args()
    assert args.reference.resolve()!=args.trial.resolve() and args.before.resolve()!=args.after.resolve()
    old, new = (k.read_text(encoding='utf8',errors='replace') for k in (args.reference,args.trial))
    assert not records(old,'THREADS')
    for data in (old,new):
        assert 'LogExit: Exiting.' in data
        jets(data)
        crest(data)
        breakup(data)
    # The cancelled random preview can finish computing an unvisited jet.
    def visited(text):
        return [r for r in records(text,'JET') if int(parse(r)['seed']) in AREAS]
    assert visited(old) == visited(new)
    for tag in ('BRINK','PLUNGE','GROVE','CRAG','TALUS','BASIN'):
        assert records(old,tag) == records(new,tag), tag
    if args.control:
        assert not records(new,'THREADS')
    else:
        threads(new)
    last = compare(bursts(args.reference,args.before),bursts(args.trial,args.after))
    if args.lip:
        paired_probes(old,new,last)
