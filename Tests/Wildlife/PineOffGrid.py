"""Held-out poses between author keys and a second Wildwood census.
Read-only. Requires the pins in PineSpring.md and one real two-visit log.
"""
import math
import re
import sys
from pathlib import Path
import PineSpringImport as bridge
import PineLandingCheck as mesh
import PineWindfall as walk

np=mesh.np
spring=bridge.spring
require=spring.require


def census(text,site):
    require('LogExit: Exiting.' in text,'incomplete')
    visits=text.split('VALLEY_GENESIS recipe=8')[1:]
    require(len(visits)==2,'Wildwood visits')
    controls=None
    for part in visits:
        require(part.count('WILDS_UNDERSTORY digest=845b1ddb parents=8922 ')==1 and
                part.count('WOODLAND_SEATS total=8922 missing=0')==1 and
                part.count('WOODLAND_EARLY count=473 ids=e6b20b34dc009313 parts=477 stamp=935b84b7db428fe9 ')==1,
                'different signed trial')
        pts=sorted((int(k),float(x)*.01,float(y)*.01) for k,x,y in re.findall(
            r'WILDS_SITE kind=(\d+) p=X=([-0-9.]+) Y=([-0-9.]+)',part))
        squirrels=[p[1:] for p in pts if p[0]==6]
        require(len(squirrels)==38 and len(set(squirrels))==38,'changed or duplicate climber')
        nearest=min(math.dist(site,p) for p in squirrels)
        require(nearest>9.1,'potential live candidate, review')
        require(controls is None or controls==squirrels,'different climbers')
        controls=squirrels
        print('signed census',len(squirrels),'nearest m',nearest,'eligible from existing homes',0)


def cuts():
    raw,src=bridge.source()
    _,doc,data,parent,*_=src
    skin=mesh.Skin(raw)
    rig=spring.land.rig
    best=100.
    worst=n=0
    bind=spring.land.esc['binding'](spring.land.esc['art']['build']())
    for k,animation in enumerate(doc['animations']):
        tracks={}
        role=animation['name']
        for channel in animation['channels']:
            sample=animation['samplers'][channel['sampler']]
            tracks[channel['target']['node'],'rotation']=rig['vectors'](doc,data,sample['output'])
        for i in range(96):
            # An irrational phase step, independent of grid and midpoint cuts.
            f=((i+96*k+.5)*math.sqrt(2.))%1.
            t=(i+f)/96.
            values={}
            for key,keys in tracks.items():
                a,b=keys[i],keys[i+1]
                angle=math.acos(min(1.,spring.dot(a,b)))
                require(angle<.5,'unstable rotation')
                mix=f if angle<1.e-5 else math.sin(f*angle)/(math.sin(f*angle)+math.sin((1.-f)*angle))
                values[key]=spring.land.unit(spring.add(a,spring.mul(spring.sub(b,a),mix)))
            mat=rig['mats'](doc['nodes'],parent,values)
            frame=spring.frame(role,t)
            direct=mesh.place(skin.vertices(mat),frame)
            best=min(best,float(direct[:,2].min()))
            _,anchors,_=spring.pose(bind,role,t)
            for paw,goal in anchors.items():
                actual=mesh.place(100.*np.array(mat[paw])[:,3],frame)
                worst=max(worst,math.dist(actual,goal))
                n+=1
    require(worst<.04 and best>.02 and n>800,'contact')
    print('PASS off-grid poses',384,'planted samples',n,'drift mm',10.*worst,'lowest ground mm',10.*best)


if __name__=='__main__':
    trees,old,current=map(Path,sys.argv[1:])
    src=walk.read(trees,old)
    text=current.read_text(errors='replace')
    census(text,src[1])
    for bad in (text.replace('WOODLAND_SEATS total=8922','WOODLAND_SEATS total=8921',1),
                text.replace('WILDS_SITE kind=6 ','WILDS_SITE kind=3 ',1),
                text.replace('stamp=935b84b7db428fe9 holds','stamp=aaaaaaaaaaaaaaaa holds',1)):
        try:census(bad,src[1])
        except ValueError:continue
        raise ValueError('bad census accepted')
    cuts()
