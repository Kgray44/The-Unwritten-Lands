"""Exercise 7901 receipts in memory only on the old Den149G/H logs."""
from pathlib import Path
import re
import sys

import InstalledRestore as load
from InstalledWalk import arch,require,verify

OLD='SM_Blowdown_UndercutRib_Physical'
NEW='SM_Blowdown_UndercutBark_Physical'


def fixture(text):
    arch(text,3303,False)
    text=text.replace('LogInit: Command Line: ','LogInit: Command Line: -WoodlandRootBark ')
    text=text.replace(OLD,NEW)
    def registered(m):
        return (m[1]+'WOODLAND_ARCH surface=7901 generation='+m[2]+' asset='+
                '/Game/UnwrittenLands/Verdant/Relics/'+NEW+'.'+NEW+'\n'+m[0])
    return re.sub(r'(?m)^([^\r\n]*?)WOODLAND_BODY installed=1 version=3303 source=\d+ generation=(\d+)',
                  registered,text)


def rejects(op):
    try:
        op()
    except ValueError:
        return
    raise AssertionError('unexpected pass')


def test(profile,stamp,first,restart):
    require(__debug__ and profile.parent.name=='Tests' and profile.name.startswith('BookRoute-'),
            'private profile only')
    after=load.ShelterRestore.cove().snapshot(profile)
    original=load.verify(first,restart,stamp,after,profile)
    a,b=fixture(first),fixture(restart)
    def trial(x,y):
        return load.verify(x,y,stamp,after,profile,True)
    require(original==trial(a,b),'changed installation')
    rejects(lambda:arch(first,3303,True))
    rejects(lambda:arch(a,3303,False))
    rejects(lambda:arch(a,3302,True))
    rejects(lambda:trial(a,restart))
    rejects(lambda:trial(first,b))
    rejects(lambda:verify(a.replace(NEW,OLD,1),3303,True))
    rejects(lambda:trial(a,b.replace(NEW,OLD)))
    rejects(lambda:trial(a,b.replace('revision=3303 asset=', 'revision=3303 asset=old',1)))
    count=8
    for text in (a,b):
        marker=re.search(r'WOODLAND_ARCH [^\r\n]*',text)[0]
        for before,after_value in (('-WoodlandRootBark',''),('-RenderOffscreen',''),
                    ('-WoodlandRootBark','-WoodlandRootBark -WoodlandRootBark'),
                    (marker,''),(marker,marker+'\n'+marker),
                    (marker,marker.replace('7901','7900')),
                    (marker,marker.replace('generation=2','generation=4')),
                    (marker,marker.replace('Bark','Rib'))):
            changed=text.replace(before,after_value,-1 if before.startswith('-') else 1)
            require(changed!=text,'control absent')
            rejects(lambda:arch(changed,3303,True))
            count+=1
        moved=text.replace(marker,'',1).replace('WILDS_WALK start=',marker+'\nWILDS_WALK start=',1)
        rejects(lambda:arch(moved,3303,True))
        count+=1
    print('PASS 3 original 3303 visits and 3 simulated 7901 bindings, rejected',count)


if __name__=='__main__':
    require(len(sys.argv)==5,'expected private profile, pre-load digest, Den149G and Den149H')
    test(Path(sys.argv[1]).resolve(strict=True),sys.argv[2],
         *(Path(f).read_text(errors='replace') for f in sys.argv[3:]))
