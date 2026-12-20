"""Check the two editor reductions against the same measured Wildwood ground.
Usage: StagPatch.py STAG.glb BED.bin WALK.log [NATIVE.log]
Without a native log, exercise the reader with quantized source data only.
"""
import math
from pathlib import Path
import re
import sys
import StagRim as rim

require = rim.require
rest = rim.rest


def read(text):
    records = [line.split('STAG_PATCH ', 1)[1].strip() for line in text.splitlines()
               if 'STAG_PATCH ' in line]
    require(text.count('STAG_SOLES accepted=') == text.count('STAG_SOLES accepted=1') == 1,
            'requires one passing native sole check')
    def take(pattern):
        require(records, 'truncated footprint')
        match = re.fullmatch(pattern, records.pop())
        require(match, 'unexpected footprint row')
        return match.groups()
    records.reverse()
    result = []
    prev = 50001
    for lod in (0, 1):
        faces = int(take(fr'begin={lod} faces=(\d+)')[0])
        require(0 < faces < prev and faces <= (12000 if lod else 50000), 'face budget')
        prev = faces
        groups = [{} for _ in range(4)]
        ids = set()
        while records and records[-1].startswith('lod='):
            fields = take(fr'lod={lod} row=(\d+) index=(\d+) limb=([0-3]) p=([-0-9.,]+) '
                          r'heel=(\d+) total=(\d+) other=0')
            row, index, limb = map(int, fields[:3])
            p = tuple(map(float, fields[3].split(',')))
            heel, total = map(int, fields[4:])
            require(row == len(ids) < 4096 and index not in ids, 'missing or repeated vertex')
            require(65531 <= total <= 65539 and 0 <= heel <= total, 'bad skin weights')
            require(len(p) == 3 and p[2] <= 5 and math.dist(p, rest.SOLES[limb]) < 15
                    and limb == min(range(4), key=lambda i: math.dist(p, rest.SOLES[i])),
                    'foreign sole vertex')
            ids.add(index)
            groups[limb][index] = (p, heel/total)
        count = int(take(fr'end={lod} rows=(\d+)')[0])
        require(count == len(ids) and all(len(g) >= 3 for g in groups), 'incomplete footprint')
        result.append(groups)
    require(not records, 'another footprint')
    return result


def control(lower):
    lines = []
    for lod, faces in enumerate((46000, 10500)):
        lines.append(f'STAG_PATCH begin={lod} faces={faces}')
        row = 0
        for limb, group in enumerate(lower):
            for index, (p, weight) in group.items():
                xyz = ','.join(f'{v:.8f}' for v in p)
                lines.append(f'STAG_PATCH lod={lod} row={row} index={index} limb={limb} '
                             f'p={xyz} heel={round(weight*65535)} total=65535 other=0')
                row += 1
        lines.append(f'STAG_PATCH end={lod} rows={row}')
    lines.append('STAG_SOLES accepted=1')
    text = '\n'.join(lines)
    for old, new in [('row=0 ', 'row=1 '), ('other=0', 'other=1'), ('limb=0', 'limb=1'),
                     ('total=65535', 'total=0'), ('end=0', 'end=1'), ('accepted=1', 'accepted=0'),
                     ('begin=1', 'begin=0'), ('rows=3144', 'rows=3145'), ('faces=10500', 'faces=60000')]:
        require(old in text, 'stale control')
        try:
            read(text.replace(old, new, 1))
        except ValueError:
            continue
        raise AssertionError(old)
    print('Source control only, 9 damaged captures rejected')
    return read(text)


def envelope(models,k):
    # local grade components in the rest frame. At each direction, the
    # average support point of the three lower hulls is a support point
    # of their Minkowski average. Weight the hock by the same ratios.
    planes=[(rad*math.cos(i*math.pi/32),rad*math.sin(i*math.pi/32)) for rad in (0.,.04,.08,.12,.16,.20) for i in range(64 if rad else 1)]
    groups=[list(m[k].values()) for m in models]
    candidates=[]
    for x,y in planes:
        def depth(pair):
            (a,b,c),_=pair
            return c+x*a+y*b
        samples=[min(g,key=depth) for g in groups]
        point=tuple(sum(q)/len(q) for q in zip(*(p for p,_ in samples)))
        candidates.append((point,sum(w for _,w in samples)/len(samples)))
    return [candidates[i] for i in rim.select(dict(enumerate(candidates)),rim.RANGES[k+1]-rim.RANGES[k])]


def check(source, bed, walk, native=None):
    legs = rest.quiet(source)
    lower = rim.vertices(source)
    samples = rim.rim(lower)
    models = read(native.read_text(errors='replace')) if native else control(lower)
    height = rest.terrain(bed)
    sites = rest.route(walk, height)
    if native:
        # Confirm the actual imported contact sites. Never infer a new
        # footprint at runtime from whichever LOD is currently displayed.
        expected = [(*p,w) for k in range(4) for p,w in envelope([lower,*models],k)]
        require(len(expected)==len(samples) and all(math.dist(a,b)<1.e-6 for a,b in zip(expected,samples)),
                'review changed reduction before using the joint footprint')
    passed = True
    for lod, groups in enumerate(models):
        for label, offsets in [('stops', [0.]), ('angles', [(i+.271)*math.tau/11 for i in range(11)]),
                               ('transfer', [(i+.683)*math.tau/53 for i in range(53)])]:
            clearances = []
            for pos, angle in sites:
                for yaw in offsets:
                    gap, up = rim.world(pos, angle+yaw, height)
                    for k, (leg, group) in enumerate(zip(legs, groups)):
                        low = min(gap(s[:3]) for s in samples[rim.RANGES[k]:rim.RANGES[k+1]])
                        _, points = rim.deformed(group, leg, up, rim.fit(low, 0.))
                        clearances.append(min(map(gap, points)))
            print('lod', lod, label, len(clearances), 'clipped', sum(g < 0 for g in clearances),
                  'clearance mm', 10*min(clearances), 10*max(clearances))
            passed &= min(clearances) >= 0 and max(clearances) < .25
    require(passed, 'reduced footprint lost contact')


if __name__ == '__main__':
    check(*map(Path, sys.argv[1:]))
