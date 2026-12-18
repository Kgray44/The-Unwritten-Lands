"""Run a private cross-build Windward return using a disposable 099 field walk."""
import argparse
import hashlib
import math
from pathlib import Path
import re
import sys

import Package as host
import UnrealLease


def read_walk(log):
    if ('LogExit: Exiting.' not in log or 'GENESIS_DISCOVERY gaze=active field=ready' not in log
            or re.search(r'Ensure condition failed|Fatal error|: Error:|Moved to a safe landing', log)):
        raise ValueError('Unclean session or unsafe landing')
    points = re.findall(r'FindFloor: BP_ThirdPersonCharacter.*?location X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)', log)
    if not points:
        raise ValueError('Missing controller movement trace')
    return tuple(map(float, points[-1]))


def check(original, run):
    saved = read_walk(original)
    landed = read_walk(run)
    if math.hypot(*saved[:2]) < 100 or math.dist(saved, landed) > 10:
        raise ValueError(f'Expected the old spot {saved}, got {landed}')
    if 'GENESIS_NOTICE Waymark saved' not in original or 'WILDS_SURVEY ' in original:
        raise ValueError('Expected a pre-wildlife bookmark')
    visits = re.findall('GENESIS_ISLAND digest=([a-f0-9]+)', run)
    if (len(visits) != 4 or visits[0] != visits[1] or visits[1] != visits[3]
            or visits[0] != '84a44bd3' or visits[2] == visits[0]):
        raise ValueError(f'Expected Windward, old bookmark, new world, old bookmark. Got {visits}')
    starts = re.split(r'GENESIS_ISLAND digest=[a-f0-9]+', run)[1:]
    for visit, notice in zip(starts[1:], ('Latest save', 'New island saved', 'Save 2 of 2')):
        if 'GENESIS_NOTICE ' + notice not in visit:
            raise ValueError(f'Missing {notice}')
    sites = []
    for visit in starts:
        survey = re.findall(r'WILDS_SURVEY groups=(\d+)', visit)
        groups = re.findall(r'WILDS_SITE kind=(\d+) p=([^\r\n]+)', visit)
        if survey != [str(len(groups))] or not groups or not re.search(r'WILDS_VIEW .* subjects=[1-9]', visit):
            raise ValueError('Missing single authority survey or presented subjects after travel')
        sites.append(sorted(groups))
    if (sites[0] != sites[1] or sites[1] != sites[3] or sites[2] == sites[1]
            or set(k for k, _ in sites[1]) != set('012345')):
        raise ValueError('Wildlife habitat changed on return or carried over to a new world')
    # The two generation counts precede the digest. The survey follows it.
    builds = run.split('GENESIS_ISLAND ')
    for index in (0, 1, 3):
        grove = re.findall(r'GENESIS_GROVE SM_FirNanite count=(\d+)', builds[index])
        rocks = re.findall(r'GENESIS_GROVE SM_BoulderFit count=(\d+)', builds[index])
        audit = re.findall(r'WILDS_PERCH rocks=([1-9]\d*) decorativeBatches=[1-9]\d* trunks=([1-9]\d*)', starts[index])
        if len(grove)!=1 or len(rocks)!=1 or audit != [(rocks[0], grove[0])]:
            raise ValueError('Perch survey did not select the physical outcrops and forest')
    if re.search(r'WILDS_POOL .* invalid=[1-9]', run):
        raise ValueError('Fish contact failure')
    return len(sites[1]), math.dist(saved, landed)


def run(letter):
    source = 'BookRoute-099-Field'
    original = (host.LOG / (source + '.log')).read_text(errors='replace')
    read_walk(original)
    key = 'Expedition-Return-' + letter
    log = host.LOG / (key + '.log')
    profile = host.ROOT / 'Tests' / key
    mark, = (host.ROOT / 'Tests' / source / 'Saved/SaveGames').glob('Probe_*.sav')
    if mark.is_symlink() or not 0 < mark.stat().st_size <= 65536:
        raise ValueError('Invalid private fixture')
    data = mark.read_bytes()
    if not data.startswith(b'GVAS') or log.exists() or profile.exists():
        raise ValueError('Use an original fixture and a fresh trial letter')
    destination = profile / 'Saved/SaveGames' / mark.name
    # The parent does not create files until the normal lease is admitted.
    events = {95: 'Input.+key L', 96: 'Input.-key L', 185: 'Shot',
              260: 'Input.+key N', 261: 'Input.-key N', 350: 'Shot',
              435: 'Input.+key B', 436: 'Input.-key B', 550: 'Shot'}
    args = [host.UE / 'Engine/Binaries/Win64/UnrealEditor.exe', Path('UnwrittenLands.uproject').resolve(),
            '/Game/UnwrittenLands/Worlds/Maps/L_Windward', '-game', '-NoAutoRecompile', '-NoLiveCoding',
            '-NoP4', '-NoRestoreOpenAssets', '-unattended', '-SaveToUserDir', '-WaymarkTest',
            '-UserDir=' + profile.as_posix(), '-abslog=' + log.as_posix(), '-RenderOffscreen',
            '-Windowed', '-ForceRes', '-ResX=1536', '-ResY=864', '-FreeGaze', '-FieldCamera',
            '-LivingWilds', '-WildsAudit', '-Deterministic', '-fps=60', '-seconds=11',
            '-LogCmds=LogCharacterMovement VeryVerbose', '-ExecCmds=CsvProfile FRAMES=590',
            '-csvExecCmds=' + ','.join(f'{frame}:{cmd}' for frame, cmd in events.items())]
    prepare = """import hashlib, subprocess, sys
from pathlib import Path
dst, src = map(Path, sys.argv[1:3])
dst.parents[2].mkdir()
dst.parent.mkdir(parents=True)
data = src.read_bytes()
if hashlib.sha256(data).hexdigest() != sys.argv[3]:
    raise RuntimeError('Fixture changed before admission')
with dst.open('xb') as out:
    out.write(data)
sys.exit(subprocess.call(sys.argv[4:]))
"""
    digest = hashlib.sha256(data).hexdigest()
    rc = UnrealLease.run('core', key, 8 << 30, 6 << 30,
                         [sys.executable, '-B', '-c', prepare, str(destination), str(mark), digest, *map(str, args)])
    if rc:
        sys.exit(rc)
    if mark.read_bytes() != data or destination.read_bytes() != data:
        raise ValueError('Original or copied bookmark changed')
    if len(list(destination.parent.glob('Probe_*.sav'))) != 2:
        raise ValueError('Expected only the copied bookmark and the new island')
    groups, error = check(original, log.read_text(errors='replace'))
    print(f'PASS {groups} groups on return, position error {error:.3f} cm, intact fixture {digest}')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('letter', choices='ABCDEFGHIJKLMNOPQRSTUVWXYZ')
    run(cli.parse_args().letter)
