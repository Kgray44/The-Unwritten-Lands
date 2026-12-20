"""Opposite views of the same sliding leaf. Separate from StormView's two 800-frame holds.
Run a fresh 24 Hz profile for each side with Storm153A flags plus -ZephyrBarkFilm.
Use 1810 frames. Compare the full logs with --pair LEFT RIGHT. Inspect the actual
frames separately. Matching projection alone cannot establish visibility.
"""
from pathlib import Path
import argparse
import math
import re
import StormView

EVENT = '9537249463940356182'
PARENT = '876186173526'
WINDOW = range(1709, 1713)


def route(right=False):
    events = [x for x in StormView.commands().split(',') if int(x.split(':')[0]) < 1700]
    events += ['1700:Genesis.BookRoute Storm' + ('Right' if right else 'Left'),
               '1704:Genesis.BookRoute RidgeEye']
    events += [f'{i}:Shot' for i in range(1705, 1717)]
    return ','.join(events)


def need(value, reason):
    if not value:
        raise ValueError(reason)


def point(value):
    v = tuple(map(float, value.split(',')))
    need(len(v) == 3 and all(math.isfinite(x) for x in v), 'invalid point')
    return v


def read(text, right):
    need('Log file closed,' in text and not re.search('Fatal error|Ensure condition|: Error:', text),
         'failed session')
    command, = re.findall(r'LogInit: Command Line: (.+)', text)
    need({'-ZephyrLeafSlide', '-ZephyrLeafFit', '-ZephyrBarkFilm', '-fps=24', '-Deterministic'}
         <= set(command.split()) and 'ZEPHYR_CONTROL reversed=1' not in text, 'different conditions')
    def rows(name):
        for m in re.finditer(r'\]\[\s*(\d+)\]LogTemp: Display: ' + name + r' (.+)', text):
            fields = [x.split('=', 1) for x in m[2].split() if '=' in x]
            d = dict(fields)
            need(len(d) == len(fields), 'duplicate field')
            yield m.start(), int(m[1]), d
    (a, _, foot), = rows('WOODLAND_FOOTING')
    (b, _, link), = rows('WOODLAND_STORM')
    (c, _, body), = rows('WOODLAND_BODY')
    generation = body['generation']
    need(a < b < c and foot['ok'] == link['linked'] == body['installed'] == '1' and
         generation == link['generation'] == foot['generation'] and int(generation) > int(body['source']) > 0
         and body['version'] == '3303' and body['stamp'] == '935b84b7db428fe9'
         and link['event'] == EVENT and link['standing'] == '876186304598', 'wrong installation')
    views, sites, eyes = (list(rows(k)) for k in ('WOODLAND_VIEW', 'REGION_SITE', 'RIDGE_EYE'))
    need(len(views) == len(sites) == len(eyes) == 2, 'incomplete camera sequence')
    stop = c
    for i, side in enumerate((-1, 1 if right else -1)):
        p, frame, view = views[i]
        q, frame2, site = sites[i]
        r, frame3, eye = eyes[i]
        need(stop < p < q < r and frame == frame2 == (101, 701)[i] and frame3 == (319, 705)[i]
             and view['event'] == EVENT and view['generation'] == generation and
             int(view['side']) == side and view['item'] == views[0][2]['item'] and int(view['item']) >= 0
             and float(view['range_cm']) > 0 and site['name'] == ('StormRight' if side > 0 else 'StormLeft')
             and site['target'] == sites[0][2]['target'] and site['digest'] == '845b1ddb'
             and eye['detached'] == '1' and eye['xyz'] == site['xyz'] and abs(float(eye['fov'])-83) <= .01,
             'wrong body or eye')
        x,y,z = (t-e for t,e in zip(point(site['target']), point(eye['xyz'])))
        aim = math.atan2(z, math.hypot(x,y)), math.atan2(y,x)
        need(all(abs(math.remainder(v-math.degrees(a),360)) < .02
                 for v,a in zip(map(float, eye['direction'].split(',')), aim, strict=True)), 'aim')
        stop = r
    need(float(eyes[0][2]['rain']) >= .99 and float(eyes[1][2]['rain']) <= .01, 'rain')
    frames = {}
    for pos, _, d in rows('ZEPHYR_STORM'):
        tick = int(d['tick'])
        need(pos > c and d['generation'] == generation and d['event'] == EVENT and d['roots'] == '1'
             and (not frames or tick == next(reversed(frames))+1), 'stale event')
        frames[tick] = pos
    need(1101 in frames and 1717 in frames and frames[1704] < stop < frames[1705], 'short or misaligned')
    def contacts(name):
        result = {}
        for pos, frame, d in rows(name):
            tick = int(d['tick'])
            if tick not in WINDOW:
                continue
            need(frames[tick-1] < pos < frames[tick] and (frame-tick)%1000 in (0,1)
                 and tick not in result and d['parent'] == PARENT, 'ambiguous slide')
            result[tick] = d
        need(list(result) == list(WINDOW), 'missing paired contact')
        return result
    bark = contacts('ZEPHYR_BARK')
    fans = contacts('ZEPHYR_BARK_FILM')
    history = []
    for tick in WINDOW:
        d, f = bark[tick], fans[tick]
        need(d['generation'] == generation and d['event'] == EVENT and d['fitted'] == '1' and
             d['sliding'] == d['drawn'] == d['framed'] == '1' and d['embedded'] == '0' and
             -.001 <= float(d['min_mm']) <= float(d['max_mm']) < 1000, 'contact')
        age = float(f['age'])
        xyz = point(f['xyz'])
        need(0 <= int(f['slot']) < 24 and 0 <= int(f['kind']) <= 3 and 0 <= int(f['row']) < 8922
             and 1 <= int(f['seat']) <= 4 and 0 < float(f['scale']) <= 1 and
             .01 <= float(f['length']) <= .13 and 0 < age < 15 and
             math.dist(xyz, tuple(t*.01 for t in point(site['target']))) < 7, 'invalid flake')
        identity = (f['parent'], f['kind'], f['slot'], f['row'], f['seat'], point(f['anchor']), f['length'])
        if history:
            need(identity == history[-1][0] and abs(age-history[-1][1]-1/24) < 1.e-6
                 and math.dist(xyz,history[-1][2]) < .5, 'reused slot')
        history.append((identity, age, xyz))
    return history, point(site['xyz']), site['target'], eye['sun'], eye['cloud']


def pair(left, right):
    first, a, *base = read(left, False)
    second, b, *other = read(right, True)
    need(base == other and math.dist(a,b) > 750 and first == second, 'different leaf, light, pose or viewpoints')
    print('Paired projected contacts', len(first), 'parent, kind, slot, row, seat, origin and length', first[0][0])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument('--right', action='store_true')
    mode.add_argument('--pair', nargs=2, type=Path)
    args = parser.parse_args()
    if args.pair:
        pair(*(f.read_text(encoding='utf8') for f in args.pair))
    else:
        print(route(args.right))
