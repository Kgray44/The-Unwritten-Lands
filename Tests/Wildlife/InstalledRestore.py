"""V10 Wildwood 3303. Print the private load CSV or verify two real processes.

Keep the first InstalledWalk Interrupt run, after clean exit record
ShelterRestore.py Wildwood --snapshot PROFILE. Then use the same profile,
build and mounted assets, add -WayfinderSkipFront, and use this file's
commands for 2220 frames at 24 Hz. After clean exit use
InstalledRestore.py --check PROFILE FIRST_LOG LOAD_LOG PRE_LOAD_SHA.
Read only. No restoration of transient poses or authority is inferred.
"""
import argparse
from pathlib import Path
import re

import FeedingMarks
import InstalledWalk
import RibPair
import ShelterRestore
import TestDeparture
from InstalledWalk import KEY, TREE, EVENT, only, require


def commands():
    # In Den149F, B to registered cover took 581 ticks, well over
    # the older load route's 430. Retain the same L and B inputs.
    route = ShelterRestore.restart('Wildwood', KEY)
    def move(row):
        tick, cmd = row.split(':', 1)
        return f'{int(tick)+300}:{cmd}' if int(tick) >= 1320 else row
    return ','.join(map(move, route.split(',')))


def check_profile(text, profile, load):
    line = only(r'(?m)^LogInit: Command Line: ([^\r\n]+)', text)
    args = set(line.lower().split())
    needed = {'-waymarktest','-savetouserdir','-bookroute','-covemenureview','-warrensupport',
              '-warrenreserve','-woodlandgroundpath','-warrensigns','-warrencover','-fps=24'}
    require(needed <= args and ('-wayfinderskipfront' in args) == load, 'wrong trial')
    match = re.findall(r'(?:^|\s)-userdir=("[^"]+"|[^\s"]+)', line, re.I)
    require(len(match) == 1 and Path(match[0].strip('"')).resolve(strict=True) == profile,
            'unrelated private profile')


def evidence(data, generation, withdrawal):
    # UObject, instance, and ticket numbers are local. Resolve each one
    # again before comparing persistent identifiers and actual geometry.
    site = rf'key={KEY} generation={generation} '
    instance, rear = only(rf'WILDS_CHAMBER key={KEY} event={EVENT} generation={generation} '
                          r'instance=(\d+) turn_cm=23 rear_cm=([\d.]+)',data)
    lip = only(rf'WILDS_MOUTH id={EVENT} tree={TREE} key={KEY} lip=([-\d.,]+) out=([-\d.,]+)',data)
    face = only('WILDS_SUPPORT view=approach '+site+rf'event={EVENT} tree={TREE} instance={instance} '
                r'surface=\d+ face=(\d+) probes=9 ', data)
    require(data.count('WOODLAND_EXTERIOR ') == 6, 'missing exterior survey')
    trace = data.split(f'WILDS_WALK start={KEY} ')[1].split('WILDS_WALK stop=pass')[0]
    hidden = re.findall('WILDS_HIDE '+site+r'clock=[\d.]+ along=([-\d.]+)',trace)
    require(len(hidden) == (1 if withdrawal else 2) and
            all(abs(float(a)+.52) <= .001 for a in hidden), 'missing or displaced occupant')
    require(trace.index('WILDS_HIDE '+site) < trace.index('WILDS_WALK event=inside '+site),
            'late chamber')
    mark = FeedingMarks.read(data, KEY)
    return lip, rear, face, mark


def verify(first, load, before, after, profile, bark=False):
    for i, text in enumerate((first, load)):
        check_profile(text, profile, bool(i))
        args=only(r'(?m)^LogInit: Command Line: ([^\r\n]+)', text).lower().split()
        require(('-woodlandrootbark' in args)==bark,'different arch surface')
        if bark:
            stem='SM_Blowdown_UndercutBark_Physical'
            asset='/Game/UnwrittenLands/Verdant/Relics/'+stem+'.'+stem
            markers=re.findall(r'WOODLAND_ARCH ([^\r\n]+)',text)
            generations=re.findall(r'WILDS_COVER begin=(\d+) ',text)
            require(markers==[f'surface=7901 generation={g} asset={asset}' for g in generations],
                    'unmatched surface generation')
    ShelterRestore.verify(first, load, 'Wildwood', KEY, before, after)
    original = InstalledWalk.verify(first, 3303, bark)
    visits = first.split('VALLEY_GENESIS recipe=8')[1:]
    TestDeparture.hold(visits[0], KEY, original[0][1])
    loaded = load.split('VALLEY_GENESIS recipe=8')[1]
    installed = InstalledWalk.installation(loaded, 3303)
    gen = str(installed[1])
    instance = only(rf'WILDS_CHAMBER key={KEY} event={EVENT} generation={gen} instance=(\d+) ', loaded)
    trace = loaded.split(f'WILDS_WALK start={KEY} ')[1].split('WILDS_WALK event=guarded ')[0]
    RibPair.sample(trace, KEY, gen, str(EVENT), instance, 3303, bark)
    records = [evidence(data, row[1], i != 0) for i,(data,row) in
               enumerate(zip([*visits,loaded], [*original,installed], strict=True))]
    require(records[0] == records[1] == records[2], 'changed lip, stop, terrain face or marks')
    return original, installed


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root-bark',action='store_true')
    parser.add_argument('--check', nargs=4, metavar=('PROFILE','FIRST_LOG','LOAD_LOG','PRE_LOAD_SHA'))
    args = parser.parse_args()
    if not args.check:
        print(commands())
    else:
        folder, a, b, stamp = args.check
        profile = Path(folder).resolve(strict=True)
        require(__debug__ and profile.name.startswith('BookRoute-') and profile.parent.name=='Tests',
                'requires assertions and a private BookRoute profile')
        digest = ShelterRestore.cove().snapshot(profile)
        rows = verify(Path(a).read_text(errors='replace'), Path(b).read_text(errors='replace'),
                      stamp, digest, profile, args.root_bark)
        print('PASS installed rabbit and home across process restart, source/generation/error mm',rows)
