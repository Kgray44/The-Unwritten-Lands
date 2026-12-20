"""Compare the original and closer standing look on two complete Wildwood walks."""
import argparse
import re
from pathlib import Path

import FeedingMarks
import InstalledWalk
import TestDeparture
from InstalledWalk import KEY, only, require


def shot(area, generation, close):
    """One complete visit. Visibility rays do not test the colour buffer."""
    identity = FeedingMarks.read(area, KEY)
    w, h, dx, dy = only(
        rf'WILDS_MARK key={KEY} .*?generation={generation} pattern=\d+ mesh=\d+ '
        r'pads=4 stems=7 width=(\d+) height=(\d+) span_px=([\d.]+),([\d.]+)\s', area)
    require(area.count('WILDS_TRACKS_CLOSE') == int(close), 'unexpected close view count')
    if close:
        tag = rf'key={KEY} generation={generation} '
        x, y, distance, clock = map(float, only(
            'WILDS_TRACKS_CLOSE ' + tag + r'along_cm=([-\d.]+) side_cm=([-\d.]+) '
            r'range_cm=([\d.]+) clock=([\d.]+)\s', area))
        entered, guarded = (float(only('WILDS_WALK event=' + event + ' ' + tag +
                                      r'clock=([\d.]+) ', area)) for event in ('inside', 'guarded'))
        require(60 <= x <= 84 and abs(y) <= 12 and 100 < distance <= 230,
                'outside standing view')
        require(entered + .85 < clock < min(guarded, entered + 6.01) and
                area.index(f'WILDS_SIGN_EYE key={KEY} ') < area.index('WILDS_TRACKS_CLOSE ') <
                area.index(f'WILDS_SCREEN view=roof key={KEY} '), 'outside chamber wait')
    return identity, (int(w), int(h)), (float(dx), float(dy))


def inspect(text, close):
    installs = InstalledWalk.verify(text, 3303)
    visits = text.split('VALLEY_GENESIS recipe=8')[1:]
    TestDeparture.hold(visits[0], KEY, installs[0][1])
    require(text.count('WILDS_TRACKS_CLOSE') == 2*int(close), 'unpaired stops')
    photos = [shot(area, generation, close)
              for area, (_, generation, _) in zip(visits, installs)]
    require(photos[0][:2] == photos[1][:2], 'changed sign or viewport across travel')
    return photos


def compare(original, candidate):
    for before, after in zip(original, candidate, strict=True):
        require(before[:2] == after[:2], 'different ground, member, patch or viewport')
        gain = tuple(y/x for x, y in zip(before[2], after[2]))
        require(gain[0] >= 1.4 and gain[1] >= 1.8, 'insufficient screen coverage')
        print('span gain', *(round(v, 3) for v in gain))


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('original', type=Path)
    p.add_argument('--check', type=Path)
    a = p.parse_args()
    base = inspect(a.original.read_text(errors='replace'), False)
    if a.check:
        compare(base, inspect(a.check.read_text(errors='replace'), True))
        print('PASS projected spans only. Check both pairs of photographs for grass and shadow.')
    else:
        print('PASS baseline only. No closer view checked.')
