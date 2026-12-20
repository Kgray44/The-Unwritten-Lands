"""Independent footprint, substrate and camera protocol comparison."""
import argparse
from pathlib import Path
import math
import re
from itertools import combinations
import ReadTracks as track
from InstalledWalk import KEY, EVENT, only, require
from TestFeedingMarks import identity,mix,footprint
import TestFeedingMarks as feeding


def unit(k):
    return (mix(k)>>8)/16777216.


def relief(key,site):
    if key!=KEY:
        yield from footprint(key,site)
        return
    animal,pattern=identity(key,site)
    scale=.94+.12*unit(animal)
    prints=[]
    for i in range(4):
        side=1 if i%2 else -1
        hind=i<2
        x,y=(-4. if hind else 9.)*scale,(5. if hind else 3.)*side*scale
        a,b=(5.6 if hind else 3.1)*scale,(1.88 if hind else 1.43)*scale
        seed=mix(pattern+29*i)
        for dx,dy,ra,rb,n in ((-.12,0.,.705,.965,11),(.70,-.66,.116,.175,5),
                              (.87,-.22,.152,.18,5),(.84,.22,.143,.172,5),
                              (.68,.66,.122,.168,4)):
            u,v=x+dx*a,y+side*dy*b
            yield u,v,.15
            edge=[]
            for j in range(n):
                seed=(seed+1)&0xffffffff
                r=.93+.10*unit(seed)
                h=math.tau*j/n
                ex,ey=r*ra*a*math.cos(h),r*rb*b*math.sin(h)
                if n!=4:
                    yield u+.73*ex,v+.73*ey,.18
                yield u+ex,v+ey,.24 if n==4 else .31+.10*unit(seed^0xe10b)
                yield u+1.12*ex,v+1.12*ey,-.13
                edge.append((u+1.12*ex,v+1.12*ey))
            prints.append(edge)
    require(len(prints)==20 and all(separate(a,b) for a,b in combinations(prints,2)),'merged prints')
    # Native loop explicitly consumes the same 29 draws per paw before
    # shaping the seven cuttings. Use the existing end-section fixture.
    yield from list(footprint(key,site))[364:]


def separate(a,b):
    for p in (a,b):
        for (x,y),(u,v) in zip(p,p[1:]+p[:1]):
            def extent(vertices):
                z=[(u-x)*j-(v-y)*i for i,j in vertices]
                return min(z),max(z)
            (i,j),(k,l)=extent(a),extent(b)
            if j<k or l<i:
                return True
    return False


def geometry(offers,terrain):
    feeding.terrain(offers,terrain,relief)
    original=list(footprint(KEY,EVENT))
    new=list(relief(KEY,EVENT))
    require(len(new)==392 and original[:364:91]==new[:364:91] and original[364:]==new[364:],
            'anchor or cuttings changed')
    require(4*(11*5+3*5*5+4*3)+7*4==596,'index count')
    # Compare linear source colours including conversion to vertex bytes.
    # Material, light transport and actual on-screen contrast are separate.
    def light(hexcode):
        def channel(i):
            x=((hexcode>>i)&255)/255.
            y=x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
            return round(y*255.)/255.
        return sum(channel(i)*w for i,w in ((16,.2126),(8,.7152),(0,.0722)))
    prior=light(0x816443)-light(0x483325)
    current=light(0xb18b59)-light(0x2b211c)
    require(current>2.*prior>0.,'lost contrast')
    print('clean relief centres and lips',min(p[2] for p in new[:364] if p[2]>0),
          'rim max cm',max(p[2] for p in new[:364]),'linear centre-to-light-rim delta',prior,current)


def receipt(area,generation,identity):
    _,_,pattern,_,_=identity
    mesh=only(rf'WILDS_MARK key={KEY} .*?generation={generation} pattern={pattern} mesh=(\d+) ',area)
    row=f'WILDS_RELIEF key={KEY} generation={generation} pattern={pattern} mesh={mesh} clear=16 triangles=596'
    require(area.count('WILDS_RELIEF ')==1 and row+'\n' in area and
            area.index(f'WILDS_SIGN key={KEY} ')<area.index(row)<area.index(f'WILDS_MARK key={KEY} '),
            'relief unavailable')


def compare(control,trial):
    a,b=(p.read_text(errors='replace') for p in (control,trial))
    require('WILDS_RELIEF ' not in a and b.count('WILDS_RELIEF ')==2,'unpaired variant')
    photos=track.inspect(b,True)
    for old,new in zip(track.inspect(a,True),photos,strict=True):
        require(old[:2]==new[:2] and all(abs(x-y)<2. for x,y in zip(old[2],new[2])),'camera changed')
    for area,photo in zip(b.split('VALLEY_GENESIS recipe=8')[1:],photos,strict=True):
        gen=only(rf'WILDS_WALK start={KEY} mode=\w+ generation=(\d+) ',area)
        receipt(area,gen,photo[0])
    print('PASS placement and queries only. Inspect both pairs at native size.')


def fixture(log):
    text=log.read_text(errors='replace')
    require('WILDS_RELIEF ' not in text,'control required')
    photos=track.inspect(text,True)
    n=0
    for area,photo in zip(text.split('VALLEY_GENESIS recipe=8')[1:],photos,strict=True):
        generation=only(rf'WILDS_WALK start={KEY} mode=\w+ generation=(\d+) ',area)
        pattern=photo[0][2]
        mesh=only(rf'WILDS_MARK key={KEY} .*?pattern={pattern} mesh=(\d+) ',area)
        tag=f'WILDS_MARK key={KEY} '
        note=f'WILDS_RELIEF key={KEY} generation={generation} pattern={pattern} mesh={mesh} clear=16 triangles=596\n'
        patched=area.replace(tag,note+tag)
        receipt(patched,generation,photo[0])
        for bad in ('',note+note,note.replace('596','608'),note.replace('clear=16','clear=15'),
                    note.replace(f'mesh={mesh}','mesh=0'),note.replace(f'pattern={pattern}','pattern=1'),
                    note.replace(f'generation={generation}','generation=0')):
            try:
                receipt(area.replace(tag,bad+tag),generation,photo[0])
            except (ValueError,AssertionError):
                n+=1
                continue
            raise AssertionError('bad sign receipt')
    require(n==14,'missing control')
    print('PASS synthetic receipts only, rejected',n)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('offers',type=Path)
    cli.add_argument('terrain',type=Path)
    group=cli.add_mutually_exclusive_group()
    group.add_argument('--compare',type=Path,nargs=2)
    group.add_argument('--fixture',type=Path)
    args=cli.parse_args()
    geometry(args.offers,args.terrain)
    if args.fixture:
        fixture(args.fixture)
    if args.compare:
        compare(*args.compare)
