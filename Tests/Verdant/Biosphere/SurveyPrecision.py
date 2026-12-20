"""Diagnose the known survey stamp split without weakening SurveyWindows.

Supply editor controls, then --windows and Windows controls. Optionally pass
--objects Precise.log Mixed.log from the two SurveyPrecision.cpp link orders.
A successful diagnostic reproduces a discrepancy. It never certifies parity.
"""
import argparse
import re
from pathlib import Path


def require(ok, context):
    if not ok:
        raise ValueError(context)


def reference():
    # Keep one source of exact platform words with the native fixture.
    cpp = Path(__file__).with_suffix('.cpp').read_text(encoding='utf8')
    visits = {}
    for seed, body in re.findall(r'\{(\d+),(\{0x[^\n]+)', cpp):
        words = re.findall(r'0x([a-f0-9]{16})', body)
        require(len(words) == 4, seed)
        for bank in range(2):
            visits[int(seed), bank] = words[bank::2]
    require(list(visits) == [(s, b) for s in (232, 204, 17437) for b in range(2)], 'site order')
    return visits


def archive(path, target, sites):
    text = path.read_text(encoding='utf8', errors='replace')
    require('LogExit: Exiting.' in text and ('UnrealEditor.exe' in text) == (target == 0), path)
    require(not re.search(r'Fatal error|Ensure condition failed|Log.*: Error:|PROVINCE_LOWER ', text), path)
    records = re.findall(r'PROVINCE_(GROVE|UNDERSTORY|FIELD) (.*)', text)
    require([k for k, _ in records] == (['FIELD', 'GROVE']*2 + ['UNDERSTORY']*2)*3, path)
    counts, lower = {}, []
    for i, (site, words) in enumerate(sites.items()):
        start = (i//2)*6
        grove = dict(item.split('=') for item in records[start+2*(i%2)+1][1].split())
        patch = dict(item.split('=') for item in records[start+4+i%2][1].split())
        require(grove['stamp'] == patch['adults'] == words[target], (path, site, grove['stamp']))
        require(re.fullmatch('[a-f0-9]{16}', patch['patch']), (path, site))
        lower.append(patch['patch'])
        counts[site] = sum(int(grove[k]) for k in ('spruce', 'maple', 'birch'))
    require(sum(counts.values()) == 1974, counts)
    return records, counts, lower


def detail(path, sites, counts):
    # A raw dump can be a third outcome. Report it without classifying
    # compiler flags as causal or dropping any unmatched sites.
    lines = iter(path.read_text(encoding='utf8').splitlines())
    rows, matches = {}, [0, 0]
    for (seed, bank), words in sites.items():
        header = next(lines, '')
        m = re.fullmatch(fr'seed={seed} bank={bank} stamp=([a-f0-9]{{16}})', header)
        require(m, (path, seed, bank, header))
        for j, expected in enumerate(words):
            matches[j] += m[1] == expected
        for _ in range(counts[seed, bank]):
            row = next(lines, '')
            m = re.fullmatch(r'row (\d+) age=([a-f0-9]{16}) exposure=([a-f0-9]{16})', row)
            require(m, (path, seed, bank, row))
            key = seed, bank, int(m[1])
            require(key not in rows, (path, key))
            rows[key] = m[2], m[3]
    require(list(lines) == [f'matches editor={matches[0]} windows={matches[1]}'], path)
    print(path.name, 'matching signatures', 'editor', matches[0], 'Windows', matches[1])
    return rows


def diagnose(editor, windows, objects=None):
    paths = editor + windows + (objects or [])
    require(len(set(p.resolve() for p in paths)) == len(paths), 'duplicate input')
    sites = reference()
    result = []
    for target, runs in enumerate((editor, windows)):
        require(len(runs) >= 2, 'supply two distinct runs per platform')
        baseline = archive(runs[0], target, sites)
        for p in runs[1:]:
            require(archive(p, target, sites) == baseline, ('within-target drift', p))
        result.append(baseline)
    def shape(run):
        return [re.sub(r'\b(stamp|patch|adults)=[a-f0-9]{16}\b', r'\1', row) for _, row in run[0]]
    require(shape(result[0]) == shape(result[1]), 'additional field, geometry or count difference')
    require(all(a != b for a, b in zip(result[0][2], result[1][2])), 'understory split changed')
    print(len(editor), 'editor and', len(windows), 'Windows runs stable within target, 1974 adults')
    print('Cross-target identity FAIL on 6/6 groves and 6/6 understories')
    if objects:
        a, b = (detail(p, sites, result[0][1]) for p in objects)
        require(list(a) == list(b), 'tree identity or order differs between link orders')
        for j, name in enumerate(('maturity', 'exposure')):
            changed = [key for key in a if a[key][j] != b[key][j]]
            print(name, 'different words', len(changed))
            if changed:
                key = changed[0]
                print('first', key, a[key][j], b[key][j])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('editor', type=Path, nargs='+')
    parser.add_argument('--windows', type=Path, nargs='+', required=True)
    parser.add_argument('--objects', type=Path, nargs=2)
    diagnose(**vars(parser.parse_args()))
