"""O11. Read a closed Radiance capture. Never infer realtime cost or display cadence here."""
import argparse
from collections import Counter, defaultdict
import json
import math
from pathlib import Path
import re
import sys

import WildwoodPace as w

require = w.require
# Last observation ~3.18 s after release. Do not include the old f1312 camera relocation.
ROUTES = {24: (1002, 1218, 1294), 60: (1079, 1619, 1810)}


def readers(root):
    # Reuse the existing depth, generation, reset and packed-vector logic.
    sys.path.insert(0, str(root / 'Tools/Radiance'))
    try:
        import Motion, CapePair
        return Motion, CapePair
    finally:
        sys.path.pop(0)


def split(camera, rigid, full, measured, scale):
    """Current minus previous, in output pixels. Subtract before taking lengths."""
    def diff(a, b):
        return tuple((x-y)*s for x, y, s in zip(a, b, scale, strict=True))
    return dict(camera=diff(camera, (0, 0)), transform=diff(rigid, camera),
                deformation=diff(full, rigid), residual=diff(measured, full))


def raster(frames, views, buffers, motion):
    indices = [(f, k) for f, k in views if f in frames]
    require([f for f, _ in indices] == list(frames), 'Missing, duplicate or reordered family')
    keys = {k for _, k in indices}
    require(len(keys) == 1 and min(keys) > 0, 'Unstable view key')
    key = keys.pop()
    signatures = set()
    blur, cuts = defaultdict(list), []
    for f in frames:
        view = views[f, key]
        cfg = motion.configuration(view, buffers.get(f))
        p, o = cfg['primary'], cfg['output']
        require(all(motion.numbers(view[k], 4)[:2] == (0, 0) for k in ('primary', 'output'))
                and all(v.is_integer() for v in (*p, *o))
                and cfg['secondary'] == cfg['buffer'] == o == motion.numbers(view['target'], 2)
                and all(float(view[k]) == 1 for k in ('scale', 'overscan', 'crop'))
                and cfg['dynamic'] in ('0', '1'), 'Missing buffer, crop, offset or dynamic view at '+str(f))
        signatures.add((p, o, *(view[k] for k in ('aa','method','historyPct','historySamples','dynamic',
                                                 'blurShow','blurQuality','hdr','hdrTarget','mode')),
                        buffers[f]['format']))
        blur[motion.numbers(view['blur'], 1)[0]].append(f)
        require(view['cut'] in ('0', '1'), 'Invalid cut')
        if view['cut'] == '1':
            cuts.append(f)
    require(len(signatures) == 1, 'Changing raster or temporal configuration')
    return key, dict(primary=p, output=o, input_pct=cfg['input_pct'], native_input=cfg['equal_pixels'],
                     tsr=view['aa']=='4', aa=view['aa'], method=view['method'], history_request=view['historyPct'],
                     history_samples=view['historySamples'], blur_show=view['blurShow'], cuts=cuts,
                     blur_frames={x:len(v) for x,v in blur.items()}, hdr=view['hdr'])


def verify_walk(text, rate, frames, host):
    turn, release, end = ROUTES[rate]
    expected = w.EDGES[:12]+[(951,'Input.+key W'), (turn,'Input.+key V'),
                             (turn+1,'Input.-key V'), (release,'Input.-key W')]
    commands = [(int(n),k) for k,n in re.findall(r'CsvExecCommand : ([^"\r\n]+)" \[Frame (\d+)\]',text)
                if int(n)<=end]
    require([(n,k) for n,k in commands if k.lower()!='shot'] == expected, 'Unexpected walk or weather')
    line = w.single(r'LogInit: Command Line: ([^\r\n]+)',text)
    require(re.findall(r' -fps=(\d+)\b',line,re.I)==[str(rate)] and ' -deterministic' in line.lower(),
            'Not the requested fixed diagnostic')
    require('VERDANT_ARRIVAL placed=1 fallback=0' in text and 'UPLANDS digest=845b1ddb ' in text
            and 'GENESIS_FACE selected=1' not in text, 'Wrong arrival or weather')
    forest = w.single(r'WILDWOOD_FOREST digest=845b1ddb (trees=8922 bodies=8594 outside=8598 groups=\d+ ids=2f28620e5b94821d)',text)
    w.single(r'WILDWOOD_CANOPY parents=8922 snapshot=(7a44f0a524e30890)',text)
    require(all(host[f]['first'] in ('0','1') and host[f]['kit']=='0' for f in frames), 'Camera selection')
    switches = [f for f in frames[1:] if host[f]['first'] != host[f-1]['first']]
    require(len(switches)==1 and turn <= switches[0] <= turn+3 and host[end]['first']=='1', 'Perspective edge')
    speed = {f:math.hypot(float(host[f]['vx']),float(host[f]['vy'])) for f in frames}
    require(all(map(math.isfinite, speed.values())), 'Nonfinite host speed')
    moving = [f for f in frames if speed[f]>0]
    require(moving and moving[0]<=955 and release-1<=moving[-1]<end and
            len(moving)==moving[-1]-moving[0]+1, 'Missing continuous movement or stop')
    return dict(forest=forest, first_person=switches[0], moving=[moving[0],moving[-1]],
                stopped=moving[-1]+1, shots=[n for n,k in commands if k.lower()=='shot' and n in frames],
                other_view=[f for f in frames if host[f]['view']!='0'])


def drift(rows, first, last, motion):
    def vec(f, k):
        return motion.numbers(rows[f][k],3)
    eye = vec(first,'eye')
    aim = vec(first,'aim')
    span = range(first,last+1)
    return dict(frames=[first,last],
                max_eye_cm=max(math.dist(eye,vec(f,'eye')) for f in span),
                max_abs_pitch_deg=max(abs(math.remainder(vec(f,'aim')[0]-aim[0],360)) for f in span),
                max_abs_yaw_deg=max(abs(math.remainder(vec(f,'aim')[1]-aim[1],360)) for f in span))


def analyse(text, api, *, rate=None, interval=None):
    motion, cape = api
    require(text.count('RAD_STOP ')==1 and re.findall(r'RAD_STOP pending=(\d+)\b',text)==['0']
            and text.count('LogExit: Exiting.')==1
            and not re.search('Fatal error|Ensure condition|: Error:',text), 'Incomplete review')
    if rate:
        frames = range(951, ROUTES[rate][2]+1)
    else:
        require(interval and 0 < interval[0] < interval[1] < interval[0]+3200, 'Bounded raster window required')
        frames = range(interval[0],interval[1]+1)
    views, points, gpu, buffers, drops = motion.parse(text.splitlines())
    require(not drops, 'Dropped readback')
    key, cfg = raster(frames, views, buffers, motion)
    result = dict(frames=[frames[0],frames[-1]], count=len(frames), raster=cfg, pacing='NOT RUN')
    if not rate:
        return result
    host = cape.records(text, 'MOTION_HOST',frames)
    walk = verify_walk(text,rate,frames,host)
    result['walk'] = dict(walk,shots=len(walk['shots']))
    if rate==60:
        require('RAD_CRYSTAL ' in text, 'Missing simulation clock')
        expected=[n for a,b in ((952,1005),(1279,1338),(1607,1654)) for n in range(a,b+1)]
        require(walk['shots']==expected, 'Unexpected shot cadence')
        receipts = re.findall(r'\]\[\s*(\d+)\]LogCore: Display: Tracing Screenshot "ScreenShot(\d+)" taken with size: (\d+) x (\d+)',text)
        require([tuple(map(int,r)) for r in receipts]==
                [((f+1)%1000,i,*cfg['output']) for i,f in enumerate(expected)], 'Missing or shifted screenshot')
        result['shot_receipts'] = len(receipts)
    if 'RAD_CRYSTAL ' in text:
        rows = cape.records(text, 'RAD_CRYSTAL',frames)
        controls = Counter()
        prior = None
        for f in frames:
            r = rows[f]
            sim = motion.numbers(r['sim'],1)[0]
            require(int(r['key'])==key and float(r['dyn'])==0 and abs(float(r['dt'])-1/rate)<1e-5 and
                    (prior is None or abs(sim-prior-1/rate)<1e-4), 'Wrong view or simulation step')
            prior = sim
            controls[r['fog'],r['weight'],r['dyn']] += 1
        stopped = walk['stopped']
        result['after_braking'] = drift(rows,stopped,frames[-1],motion)
        if walk['shots'] and stopped<=walk['shots'][-1]+1<=frames[-1]:
            result['through_final_shot'] = drift(rows,stopped,walk['shots'][-1]+1,motion)
        result['fog'] = [dict(temporal=t, weight=v, dynamic=d, frames=n) for (t,v,d),n in controls.items()]
        result['sites'] = dict(Counter(tag for f,k,tag in gpu if f in frames and k==key and
                                       tag in ('Grass','Bough','Opening')))
    scale = tuple(o/p for o,p in zip(cfg['output'],cfg['primary']))
    signals = defaultdict(lambda:defaultdict(list))
    states = Counter()
    groups = defaultdict(lambda:defaultdict(list))
    for r in motion.observations(views,points,gpu):
        f,tag = r['f'], r['tag']
        if f not in frames or r['key']!=key:
            continue
        pt = points[f,key,tag]
        if f == frames[0] or f == walk['first_person'] or f-1 in cfg['cuts']:
            states['boundary'] += 1
        elif r['status']!='vector':
            states[r['status']] += 1
        elif 'viewDelta' not in pt:
            states['missing_split'] += 1
        else:
            parts = split(motion.numbers(pt['viewDelta'],2), r['rigid'], r['full'], r['measured'],scale)
            states['split'] += 1
            parts['rigid_residual'] = tuple((a-b)*z for a,b,z in zip(r['measured'],r['rigid'],scale))
            group = 'before_switch' if f<walk['first_person'] else 'from_switch'
            for name,vec in parts.items():
                magnitude = math.hypot(*vec)
                signals[tag][name].append(magnitude)
                if tag.startswith('Hem'):
                    groups['all'][name].append(magnitude)
                    groups[group][name].append(magnitude)
    result['hem_output_px'] = {k:{name:motion.quantiles(v) for name,v in data.items()}
                               for k,data in groups.items()}
    result['point_status'] = dict(states)
    result['output_px'] = {tag:{k:motion.quantiles(v) for k,v in group.items()} for tag,group in signals.items()}
    result['walking_lens_stable'] = not walk['other_view'] and len(cfg['blur_frames'])==1
    result['blur_zero'] = set(cfg['blur_frames'])=={0.0}
    result['unbroken_view'] = not cfg['cuts']
    result['point_limit'] = 'Matched projections, no WPO identity from fixed RAD_SITE samples.'
    return result


if __name__=='__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('log',type=Path)
    p.add_argument('--core',type=Path,default=Path(__file__).resolve().parents[3])
    mode = p.add_mutually_exclusive_group(required=True)
    mode.add_argument('--walk',type=int,choices=ROUTES)
    mode.add_argument('--raster',type=int,nargs=2)
    args=p.parse_args()
    require(args.log.stat().st_size<=32<<20,'Use one bounded diagnostic')
    print(json.dumps(analyse(args.log.read_text(encoding='utf-8',errors='replace'), readers(args.core),
                             rate=args.walk, interval=args.raster), indent=2, allow_nan=False))
