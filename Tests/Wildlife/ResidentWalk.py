"""Compare fresh 24 Hz runs around the Wildwood arrival, original then Pine."""
from pathlib import Path
import re
import sys


def read(path, native):
    log = Path(path).read_text(errors='replace')
    assert 'Engine exit requested' in log and 'FIELD_PRINT ok=1 size=1280x720' in log
    assert not re.search(r'Fatal error|Ensure condition failed|Log\w+: Error:',log)
    command, = re.findall(r'LogInit: Command Line: (.*)',log)
    assert ('-NoPineClimber' in command) != native
    actions, = re.findall(r'-csvExecCmds="([^"]+)"',command)
    assert 'Genesis.BookRoute SecondTrunk' in actions and 'Input.+key W' in actions
    visit = log.split('VALLEY_GENESIS recipe=8 digest=845b1ddb')[1]
    sites = re.findall(r'WILDS_SITE kind=6 (.+)',visit)
    assert len(sites)==len(set(sites))==38
    traces = {}
    for member,time,xyz,valid,effort in re.findall(
            r'WILDS_PATH kind=6 id=(\d+) time=(\S+) xyz=(\S+) valid=(\d) effort=(\S+)',visit):
        assert valid=='1' and (member,time) not in traces
        traces[member,time] = (xyz,effort)
    assert len(traces)>4500 and len({i for i,t in traces})==5
    if not native:
        assert 'WILDS_PINE ' not in log and 'WILDS_CLIMBER ' not in log
    else:
        bodies = re.findall(r'WILDS_CLIMBER member=(\d+) body=/Game/UnwrittenLands/Wildlife/Pine/'
                            r'PineSquirrel\.PineSquirrel bones=43 faces=4128 collision=0\b',visit)
        assert set(bodies)=={i for i,t in traces}
        rows = re.findall(r'WILDS_PINE id=(\d+) time=(\S+) run=(\d) alarm=(\d) scale=(\S+) '
                          r'miss_cm=(\S+) tail=(\S+)',visit)
        assert len(rows)==len(traces) and {(i,t) for i,t,*_ in rows}==set(traces)
        assert all(0<=float(row[5])<.001 for row in rows)
        at = [(float(t),run,alarm,tip) for i,t,run,alarm,_,_,tip in rows if i=='644628634']
        alarms = [t for t,_,a,_ in at if a=='1']
        assert 38 < min(alarms) < max(alarms) < 44 and at[-1][0]>58 and at[-1][2]=='0'
        assert len({tip for _,_,_,tip in at})>90 and {r for _,r,_,_ in at}=={'0','1'}
        print('Native samples',len(rows),'alarm interval',min(alarms),max(alarms))
    return [v for v in actions.split(',') if not v.endswith(':Shot')],sites,traces


if __name__=='__main__':
    _,old,new,*mode = sys.argv
    assert mode in ([],['--encounter'])
    a,b = read(old,False), read(new,True)
    assert a[:2]==b[:2]
    if mode:
        # Independently test the second trunk at the shutter, then walking,
        # flight from the player and the end of the alarm. No early path claim.
        def encounter(traces):
            return {k:v for k,v in traces.items() if k[0]=='644628634' and float(k[1])>=36.}
        before,after = encounter(a[2]),encounter(b[2])
        assert len(before)==560 and before==after
        print('Second trunk only: 560 matching samples starting at 36 seconds')
        sys.exit()
    assert min(t for i,t in a[2])==min(t for i,t in b[2]), 'different initial wildlife clocks'
    assert a[2].keys()==b[2].keys(), 'mismatched body samples'
    common = a[2].keys() & b[2].keys()
    assert len(common)>4500
    same = sum(a[2][k]==b[2][k] for k in common)
    print('Identical positions and effort on shared clocks',same,'of',len(common))
    assert same==len(common)
