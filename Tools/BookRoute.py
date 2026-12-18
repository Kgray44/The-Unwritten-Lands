"""One private, offscreen field book test per invocation. Use 'editor' or a published slot."""
from pathlib import Path
import argparse
import re
import sys

import Package as host
import UnrealLease


def route(wardrobe=False):
    # F10 enters through the player's actual binding. Once the book owns
    # focus, use ordinary Slate navigation instead of the player controller.
    events = {75: 'Input.+key F10', 79: 'Input.-key F10'}
    frame = 105
    # Newer books include Wardrobe just above Settings. Try a face
    # preset, back out twice and continue from that row to the journal.
    fitting = 'Up Enter Frame Enter Frame Right Frame Escape Escape ' if wardrobe else ''
    for key in ('Frame Up Up Enter Right Frame Left Down Down Down Down Down Enter '
                'Down Down Enter Frame Escape ' + fitting + 'Up Up Enter Frame Down Down Enter '
                'Frame Enter Enter Escape Frame Escape Escape').split():
        events[frame] = 'Genesis.BookRoute ' + key
        frame += 18 if key in ('Frame', 'Enter', 'Escape') else 5
    events[frame] = 'Input.+key W'
    events[frame+36] = 'Input.-key W'
    return events


def run(target, suffix):
    key = f'BookRoute-{target}-{suffix}'
    log = host.LOG / (key + '.log')
    profile = host.ROOT / 'Tests' / key
    if log.exists() or profile.exists():
        raise FileExistsError(key)
    if target == 'editor':
        cmd = [host.UE / 'Engine/Binaries/Win64/UnrealEditor.exe',
               Path('UnwrittenLands.uproject').resolve(), '/Game/UnwrittenLands/Worlds/Maps/L_Windward',
               '-game', '-NoLiveCoding', '-NoAutoRecompile', '-NoP4', '-NoRestoreOpenAssets',
               '-FreeGaze', '-FieldCamera']
    else:
        slot = host.SLOTS / str(int(target))
        job = host.load(slot / 'receipt.json')
        assert job['id'] == int(target) and all(host.load(host.LOG / f'{target}-{tag}.json')['sha']
            == job['sha'] for tag in ('verified', 'published'))
        cmd = [slot / 'Windows/UnwrittenLands/Binaries/Win64/UnwrittenLands.exe']
    wardrobe = target == 'editor' or 'Wardrobe' in job.get('controls', '')
    events = route(wardrobe)
    last = max(events) + 30
    # Benchmark mode removes the audio device and changes the navigation rows.
    # Use the fixed simulation clock without dropping the offscreen mixer.
    cmd += ['-unattended', '-RenderOffscreen', '-AudioRenderOffscreen', '-nosplash', '-Windowed',
            '-ForceRes', '-ResX=1536', '-ResY=864', '-SaveToUserDir', '-UserDir='+profile.as_posix(),
            '-abslog='+log.as_posix(), '-WaymarkTest', '-BookRoute', '-Deterministic', '-fps=60',
            f'-seconds={last//60+2}', '-LogCmds=LogCharacterMovement VeryVerbose',
            f'-ExecCmds=CsvProfile FRAMES={last}', '-csvExecCmds='+','.join(
                f'{k}:{v}' for k,v in events.items())]
    rc = UnrealLease.run('core', key, 8 << 30, 6 << 30, [sys.executable, '-B', '-c',
        'import sys,subprocess;sys.exit(subprocess.call(sys.argv[1:]))', *map(str, cmd)])
    if rc:
        sys.exit(rc)
    text = log.read_text(errors='replace')
    assert 'LogExit: Exiting' in text and 'GENESIS_ISLAND digest=84a44bd3' in text
    assert 'all audio being disabled' not in text, 'Quick settings needs an audio device'
    assert not re.search('Ensure condition failed|Fatal error|: Error:', text)
    keys = [v.split()[-1] for v in events.values() if v.startswith('Genesis.') and not v.endswith('Frame')]
    assert re.findall(r'GENESIS_BOOK key=(\w+) handled=1', text) == keys
    saved = profile / 'Saved'
    player = saved / 'Wayfinder/Player0'
    assert (player / 'Interface.v8.txt').read_text().split()[:7] == ['Wayfinder/8','0','100','1','0','0','95']
    note, = (player / 'Notes-v1').glob('Note_*.txt')
    assert re.fullmatch(r'Windward\s+·\s+\d{3}°\s+·\s+Wind \d+\.\d m/s\s+·\s+Rain \d+%',note.read_text(encoding='utf8'))
    xs = re.findall(r'FindFloor: BP_ThirdPersonCharacter.*?location X=([\d.-]+)',text)
    assert float(xs[-1])-float(xs[0]) > 100.
    if wardrobe:
        assert not (player / 'Wardrobe.txt').exists(), 'Discard wrote a profile'
    shots = sum(v == 'Genesis.BookRoute Frame' for v in events.values())
    assert len(list((saved/'Screenshots').rglob('ScreenShot*.png'))) == shots
    print('PASS', key, len(keys), 'Slate keys, 95% volume, high contrast, field note, walk cm', xs[-1])


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('target')
    parser.add_argument('suffix')
    args = parser.parse_args()
    if not re.fullmatch(r'editor|[0-9]{3}',args.target) or not re.fullmatch('[A-Z]',args.suffix):
        parser.error('Use editor or a three-digit slot and one uppercase trial letter')
    run(args.target,args.suffix)
