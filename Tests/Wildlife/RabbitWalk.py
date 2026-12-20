"""Compare submitted open-ground rabbit joints and existing paths by identity."""
from pathlib import Path
import re
import sys


def read(path, native):
    text=Path(path).read_text(errors='replace')
    assert 'Engine exit requested' in text and 'FIELD_PRINT ok=1 size=1280x720' in text
    assert not re.search(r'Fatal error|Ensure condition failed|Log\w+: Error:',text)
    command,=re.findall(r'LogInit: Command Line: (.*)',text)
    assert ('-NoBrushRabbit' in command)!=native and '-NoPineClimber' not in command
    actions,=re.findall(r'-csvExecCmds="([^"]+)"',command)
    assert 'Genesis.BookRoute SecondTrunk' in actions and 'Input.+key W' in actions
    visit=text.split('VALLEY_GENESIS recipe=8 digest=845b1ddb')[1]
    sites=re.findall(r'WILDS_SITE kind=[56] (.+)',visit)
    assert len(sites)==len(set(sites))>38
    assert 'WILDS_CLIMBER member=644628634 ' in visit
    assert re.search(r'WILDS_STAG member=\d+ active=1',visit)
    paths={}
    who='2670579147'
    for i,t,xyz,v,arc in re.findall(
            r'WILDS_PATH kind=5 id=(\d+) time=(\S+) xyz=(\S+) valid=(\d) effort=(\S+)',visit):
        assert v=='1' and (i,t) not in paths
        paths[i,t]=(xyz,float(arc))
    assert sum(i==who for i,t in paths)>900
    if not native:
        assert 'WILDS_BRUSH_RABBIT ' not in text and 'WILDS_RABBIT ' not in text
    else:
        shown=re.findall(r'WILDS_BRUSH_RABBIT member=(\d+) body=/Game/UnwrittenLands/Wildlife/Brush/'
                         r'BrushRabbit\.BrushRabbit bones=27 faces=3228 collision=0\b',visit)
        assert who in shown
        rows=re.findall(r'WILDS_RABBIT id=(\d+) time=(\S+) alarm=(\d) head=(\S+) ears=(\S+) '
                        r'arc=(\S+) scale=(\S+) miss_cm=(\S+)',visit)
        seen=set()
        for i,t,alarm,head,ear,arc,scale,miss in rows:
            assert i in shown and (i,t) not in seen and 0<=float(miss)<.001,(i,t,miss)
            seen.add((i,t))
            if (i,t) in paths:
                assert abs(paths[i,t][1]-float(arc))<.0006
        assert set(paths)<=seen
        live=re.findall(r'WILDS_RABBIT id=(\d+) time=(\S+) .*?planted=(\d) graze=(\S+)',visit)
        assert [(i,t) for i,t,*_ in live]==[(i,t) for i,t,*_ in rows]
        assert all(0.<=float(g)<=1. for _,_,_,g in live)
        if '-NoWildBrowse' in command or 'WILDS_BROWSE ' not in visit:
            assert any(i==who and float(g)>.99 for i,_,_,g in live)
        else:
            # Preserve the control requirement above. Bare ground can
            # legitimately prevent a full bite on this particular rabbit.
            assert any(i==who and float(g)>.35 for i,_,_,g in live)
        print('frames holding previous support',sum(int(p) for _,_,p,_ in live))
        rabbit=[(float(t),int(a),float(h),float(e),float(b)) for i,t,a,h,e,b,*_ in rows if i==who]
        assert any(h>.25 and not a and b==0 for t,a,h,e,b in rabbit)
        assert any(a and e>.95 and b==0 for t,a,h,e,b in rabbit)
        assert any(a and b>.90 for t,a,h,e,b in rabbit)
        assert any(t>48 and not a for t,a,h,e,b in rabbit)
        print('bodies',len(set(shown)),'poses',len(rows),'max joint miss cm',max(float(r[-1]) for r in rows))
    return actions,sites,paths


def compare(a,b,mode=None):
    actions,sites,old=read(a,False)
    current,places,new=read(b,True)
    assert actions==current and sites==places
    if mode=='--encounter':
        # As for the resident pine walk, later travel can match despite
        # different startup clocks. This says nothing about earlier motion.
        def encounter(rows):
            return {k:v for k,v in rows.items() if k[0]=='2670579147' and float(k[1])>=36.}
        before,after=encounter(old),encounter(new)
        assert len(before)==560 and before==after
        print('Brush rabbit only: 560 matching samples from 36s to the end')
        return
    assert mode is None
    assert old==new,(len(old),len(new),sum(v!=new.get(k) for k,v in old.items()))
    print('same route, sites and rabbit paths',len(sites),len(old))


if __name__=='__main__':
    compare(*sys.argv[1:])
