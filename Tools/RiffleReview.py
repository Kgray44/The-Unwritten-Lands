"""Compare two Windward creek surveys, first without and then with breaking foam."""
from pathlib import Path
import re
import sys

from FoamReview import inspect, batch, midpoints
from FoamPixels import images


def rows(log, tag):
    return re.findall(r'GENESIS_' + tag + r' (.*)', log)


def compare(control, candidate):
    for log in (control, candidate):
        if not all(s in log for s in ('-RibbonFilm', '-RibbonAudit', 'GENESIS_CONTACT_SURVEY PASS',
                                      'GENESIS_ISLAND digest=84a44bd3', 'LogExit: Exiting')):
            raise ValueError('Incomplete Windward ford run')
        print(inspect(log))
        print(midpoints(log, bend=True))
    if rows(control, 'RIFFLE') or '-QuietRiffles' in candidate:
        raise ValueError('Run the reference first and remove -QuietRiffles for the candidate')
    for tag in ('FOAM_BATCH', 'RIBBON', 'FOAM_VIEW'):
        data = rows(control, tag)
        if not data or data != rows(candidate, tag):
            raise ValueError('Changed probe, geometry or framing records for ' + tag)
    views = [(a, v) for a, v, _ in images(candidate)]
    if views != [(a, v) for a, v, _ in images(control)]:
        raise ValueError('Camera or screenshot mismatch')
    clock = [view['t'] for name, view in views if name == 'bend']
    if len(clock) != 36 or any(abs(t - 17.8 - i/30.) > .0001 for i, t in enumerate(clock)):
        raise ValueError('Missing fixed bend frames')
    print(batch(candidate, control))
    seen = set()
    for row in rows(candidate, 'RIFFLE'):
        fields = dict(part.split('=') for part in row.split())
        key = int(fields['id']), float(fields['t'])
        if not 0 < key[0] < 2**31 or key in seen or not .05 <= float(fields['strength']) <= 1.:
            raise ValueError('Repeated, invalid or leg-generated event ' + row)
        seen.add(key)
    if not seen:
        raise ValueError('No measured riffle response')
    print('PASS', len(seen), 'ambient responses,', len(views), 'matched views. Review appearance separately.')


if __name__ == '__main__':
    compare(*(Path(path).read_text(encoding='utf8', errors='replace') for path in sys.argv[1:]))
