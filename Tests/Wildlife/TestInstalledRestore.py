"""No launches or new records on disk. Reuse one completed Den149F-type
log as a parser control. Its return visit is not a real restart.
"""
from contextlib import redirect_stdout
import io
from pathlib import Path
import re
import sys

from InstalledRestore import KEY, commands, verify, require, only, ShelterRestore


def test(profile, original):
    csv = commands()
    require('900:Input.+key F5' in csv and f'1630:Genesis.WarrenWalk {KEY} Withdraw' in csv and
            csv.endswith('2160:Shot'), 'unexpected route')
    sha = ShelterRestore.cove().snapshot(profile)
    line = only(r'(?m)^LogInit: Command Line: ([^\r\n]+)', original)
    # Derive a parser-only positive with a different process, a new
    # registered component and a fresh ticket namespace starting at two.
    tag = 'VALLEY_GENESIS recipe=8'
    data = original.split(tag)[2]
    app = only(r'WILDS_VISIT app=(\w+) ', data)
    away = only(r'VALLEY_RETURN action=visited version=7 [^\r\n]+',original)
    mock = ('LogInit: Command Line: '+line+' -WayfinderSkipFront\n'+away+'\n'+tag+data)
    mock = mock.replace(app,'1'*32)
    for name in ('source=', 'generation=', 'begin=', 'end='):
        old, new = ('3','1') if name == 'source=' else ('4','2')
        mock = re.sub(r'\b'+name+old+r'\b', name+new, mock)
    mock = re.sub(r' surface=\d+ face=', ' surface=987654 face=', mock)
    # Keep the small set of evidence rows for mutation tests only.
    def compact(text):
        return '\n'.join(row for row in text.splitlines() if
            ('WILDS_' in row and ('WILDS_PATH ' not in row or ' id=2218310907 ' in row))
            or any(s in row for s in ('WOODLAND_', 'VALLEY_', 'LogExit: Exiting.', 'LogInit: Command Line: ')))+'\n'
    first, second = compact(original), compact(mock)
    with redirect_stdout(io.StringIO()):
        require(verify(first, second, sha, sha, profile)[1][1]==2, 'mock restart')
        bad = [('1'*32, app), (' -WayfinderSkipFront',''), ('-WarrenReserve',''),
               ('-UserDir=','-OtherDir='), ('VALLEY_RETURN action=visited version=7','missing'),
               ('tree=876188467258','tree=876188467259'), ('rear_cm=103.841','rear_cm=104.841'),
               ('face=219108','face=219109'), ('surface=987654','surface=0'), ('face=219108 probes=9','face=219108 probes=8'),
               ('along=-0.5200\n','along=-0.3100\n'), ('WILDS_HIDE key=', 'missing='),
               ('WOODLAND_EXTERIOR event=', 'missing='), ('installed=1 version=3303','installed=1 version=3302'),
               ('tier=2 faces=1224','tier=2 faces=1223'), ('WILDS_MARK key=', 'missing='),
               ('WOODLAND_RETIRE generation=', 'missing=')]
        for old,new in bad+[('save','0'*64)]:
            alternate = second.replace(old,new,1) if old != 'save' else second
            require(alternate != second or old == 'save', 'missing control '+old)
            try:
                verify(first, alternate, sha, new if old=='save' else sha, profile)
            except ValueError:
                continue
            raise ValueError('accepted '+old)
    print('PASS parser only, in-memory negatives',len(bad)+1)


if __name__=='__main__':
    require(len(sys.argv)==3 and __debug__, 'expected private profile and Den149F log')
    root=Path(sys.argv[1]).resolve(strict=True)
    require(root.parent.name=='Tests' and root.name.startswith('BookRoute-'), 'profile')
    test(root,Path(sys.argv[2]).read_text(errors='replace'))
