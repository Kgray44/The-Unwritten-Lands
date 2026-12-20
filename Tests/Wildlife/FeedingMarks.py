"""Link visible registered feeding patches on the V10 private walk.
Use after ShelterWalk.py --signs --cover with the very same log.
"""
from pathlib import Path
import re
import sys

def require(ok,why):
    if not ok:
        raise ValueError(why)


def mix(n):
    n&=0xffffffff
    n=((n^(n>>16))*0x7feb352d)&0xffffffff
    n=((n^(n>>15))*0x846ca68b)&0xffffffff
    return n^(n>>16)


def identity(key,site):
    animal=mix(key^mix(1))
    return animal,mix(animal^(site&0xffffffff)^mix(site>>32))


def read(area,key):
    def once(marker,pattern):
        matches=list(re.finditer(marker+pattern,area))
        require(len(matches)==area.count(marker)==1,'missing or duplicate '+marker)
        return matches[0]
    prefix=f'key={key} '
    sight=once('WILDS_MARK '+prefix,r'animal=(\d+) site=(\d+) generation=(\d+) pattern=(\d+) mesh=(\d+) '
                r'pads=(\d+) stems=(\d+) width=(\d+) height=(\d+) span_px=([\d.]+),([\d.]+)')
    animal,site,generation,pattern,mesh,pads,stems,w,h=map(int,sight.groups()[:9])
    dx,dy=map(float,sight.groups()[9:])
    require(min(site,generation,mesh)>0 and (animal,pattern)==identity(key,site),'wrong resident')
    require(3<=pads<=4 and 3<=stems<=7 and 1.<dx<=w and 1.<dy<=h,'hidden or out of view')
    created=once('WILDS_SIGN '+prefix,rf'animal={animal} site={site} pattern={pattern} '
                 rf'digest=([a-f0-9]{{8}}) xyz=([-\d.,]+) vertices=406 generation={generation} mesh={mesh}\b')
    eye=once('WILDS_SIGN_EYE '+prefix,rf'animal={animal} site={site} generation={generation} dot=([\d.]+) clear=1\b')
    inside=once('WILDS_WALK event=inside '+prefix,rf'generation={generation} ')
    guard=once('WILDS_WALK event=guarded '+prefix,rf'generation={generation} ')
    begin=once('WILDS_COVER begin=',rf'{generation} ')
    end=once('WILDS_COVER end=',rf'{generation} ')
    require(.98<float(eye[1])<=1. and
            begin.start()<created.start()<sight.start()<eye.start()<guard.start()<end.start()
            and begin.start()<inside.start()<sight.start(),'mark outside live visit')
    print('feeding patch',key,'generation',generation,'pads',pads,'stems',stems,'viewport',w,h,'span',dx,dy)
    return animal,site,pattern,created[1],created[2]


def verify(text,key):
    import ShelterWalk
    ShelterWalk.verify(text,'Wildwood',key,'Interrupt',True,True)
    runs=text.split('VALLEY_GENESIS recipe=8')[1:]
    a,b=[read(area,key) for area in runs]
    require(a==b,'changed resident, substrate or pattern')


if __name__=='__main__':
    require(len(sys.argv)==3,'expected <log> <resident key>')
    verify(Path(sys.argv[1]).read_text(errors='replace'),int(sys.argv[2]))
    print('PASS submission and two registered viewpoints, inspect real photographs separately')
