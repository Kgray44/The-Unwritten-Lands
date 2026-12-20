"""Recorded feeder planes and identity, synthetic projection controls only."""
import csv
from pathlib import Path
import hashlib
import math
import struct
import sys
from FeedingMarks import identity,read,require,mix

def footprint(key,site):
    animal,pattern=identity(key,site)
    def fraction(n):
        return (mix(n)>>8)/16777216.
    scale=.94+.12*fraction(animal)
    def pad(x,y,a,b,sides):
        yield x,y,.15
        nonlocal rand
        for i in range(sides):
            rand+=1
            r=.91+.14*fraction(rand)
            angle=math.tau*i/sides
            for w,z in ((.79,.21),(1.,.34),(1.12,-.13)):
                yield x+w*a*math.cos(angle)*r,y+w*b*math.sin(angle)*r,z
    rand=pattern
    for i in range(4):
        rear=i<2
        x=(-4. if rear else 9.)*scale
        y=(5. if rear else 3.)*scale*(1 if i%2 else -1)
        a,b=(5.6 if rear else 3.1)*scale,(1.88 if rear else 1.43)*scale
        yield from pad(x-.12*a,y,.82*a,b,11)
        for toe in (-1,0,1):
            yield from pad(x+(.77 if toe else .88)*a,y+.59*toe*b,.16*a,.23*b,6)
    # The actual cuttings are cambered blades. Test both end sections
    # here, keeping their midpoint and sidedness for native inspection.
    for i in range(7):
        k=pattern+i*4
        x,y=(12.+3.4*fraction(k))*scale,11.*fraction(k+1)-5.5
        dx,dy=3.*fraction(k+2)-1.,(1. if i%2==0 else -1.)*(1.2+2.7*fraction(k+3))
        r=.21/math.hypot(dx,dy)
        rand+=1
        for sign in (-1.,1.):
            yield x-.69*sign*r*dy,y+.69*sign*r*dx,.19
            yield x+dx-.24*sign*r*dy,y+dy+.24*sign*r*dx,.26+.56*fraction(rand)


def terrain(offers,grid,fixture=footprint):
    require(hashlib.sha256(offers.read_bytes()).hexdigest()=='be47279eaff90581028002be5a52d58322f170452edd70ee91a85554f9ef9bc0','mouths')
    data=grid.read_bytes()
    require(hashlib.sha256(data).hexdigest()=='eaaeac7e0dd18def7606ebf02050ec684e6252afc6e0719abda51415b02af752','grid')
    heights=struct.unpack('<66049i',data)
    def ground(x,y):
        i,j=math.floor(x/400.),math.floor(y/400.)
        dx,dy=x/400.-i,y/400.-j
        a=(j+128)*257+i+128
        if dx+dy<1.:
            return heights[a]*(1.-dx-dy)+heights[a+1]*dx+heights[a+257]*dy
        return heights[a+258]*(dx+dy-1.)+heights[a+257]*(1.-dx)+heights[a+1]*(1.-dy)
    with offers.open(encoding='utf-8-sig') as f:
        rows={int(r['Key']):r for r in csv.DictReader(f) if r['Name']=='Wildwood'}
    for key in (2712963596,1941026589,1394687182):
        row=rows[key]
        x,y,ox,oy=(float(row[k]) for k in ('X','Y','OutX','OutY'))
        x,y=x*100.+160.*ox,y*100.+160.*oy
        z=ground(x,y)
        def bed(a,b):
            return ground(x-a*ox+b*oy,y-a*oy-b*ox)-z
        along=(bed(20,0)-bed(-20,0))/40.
        across=(bed(0,12)-bed(0,-12))/24.
        def residual(a,b):
            return a*along+b*across-bed(a,b)
        worst=max(abs(residual(a,b)) for a in (-20,0,20) for b in (-12,0,12))
        require(math.hypot(along,across)<=.255 and worst<=.12,'bad feed plane')
        clip=list(fixture(key,int(row['Id'])))
        require(len(clip)==392,'wrong number of points')
        require(all(abs(a)<20. and abs(b)<12. for a,b,h in clip),'mark outside tested contact')
        require(all((residual(a,b)+h)*h>0. for a,b,h in clip),'floating rim or buried mark')
        print('PASS real feed',key,identity(key,int(row['Id'])),'cm',x,y,z,'deviation mm',round(10.*worst,6))


def controls():
    key=2712963596
    site=10167019767438754
    animal,pattern=identity(key,site)
    label=f'key={key} animal={animal} site={site}'
    data=f"""WILDS_COVER begin=9 source=8
WILDS_SIGN {label} pattern={pattern} digest=845b1ddb xyz=1,2,3 vertices=406 generation=9 mesh=37
WILDS_WALK event=inside key={key} generation=9 clock=1
WILDS_MARK {label} generation=9 pattern={pattern} mesh=37 pads=3 stems=4 width=1920 height=1080 span_px=22,39
WILDS_SIGN_EYE {label} generation=9 dot=0.9932 clear=1
WILDS_WALK event=guarded key={key} generation=9 clock=2
WILDS_COVER end=9 residents=3"""
    read(data,key)
    bad=[data.replace(a,b,1) for a,b in [('mesh=37','mesh=40'),('pads=3','pads=2'),('stems=4','stems=0'),
         ('span_px=22','span_px=0'),('span_px=22','span_px=1930'),('generation=9','generation=8'),
         (str(animal),'1'),('clear=1','clear=0'),(str(site),'1'),('vertices=406','vertices=405'),
         ('inside','hidden'),('WILDS_MARK','MISSING'),('end=9','end=5')]]
    bad.extend([data+data,data.replace(str(pattern),'1')])
    for text in bad:
        try:
            read(text,key)
        except ValueError:
            continue
        raise ValueError('accepted invalid view')
    print('PASS',len(bad),'negatives')


if __name__=='__main__':
    terrain(*map(Path,sys.argv[1:]))
    controls()
