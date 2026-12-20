"""Read one completed Wildwood 3303 profile log with -WildTravel.
Supplements InstalledWalk, InstalledRestore and ShelterWalk, never grants
a site. All tolerances are for printed centimetres and the fixed 24 Hz trial.
"""
import argparse
import math
from pathlib import Path
import re

import FeedingMarks
import InstalledWalk as live
import ShelterWalk as walk
import TestDeparture
from InstalledWalk import KEY,EVENT,TREE,require,only

MEMBER=FeedingMarks.identity(KEY,EVENT)[0]
PIVOT=11.82*(.94+.12*((FeedingMarks.mix(MEMBER)>>8)/16777216.))+.12
LIP=(-29931.60948483646,23823.90068349247)
OUT=(-.5908835846268512,.806756834131898)
FRONT,INSIDE=55.,-52.


def plane(x,y):
    # Signed provider face checked in TestInstalledWalk.corners.
    dx,dy=x+30000.,y-23600.
    require(dx>=0. and dy>=0. and dx+dy<=400.,'outside the measured triangle')
    return 816.-.020*dx+.095*dy


def station(x,y):
    x,y=x-LIP[0],y-LIP[1]
    require(abs(x*OUT[1]-y*OUT[0])<=.10,'outside the 1 mm centreline')
    return x*OUT[0]+y*OUT[1]


def tick(clock):
    at=float(clock)*24
    require(abs(at-round(at))<.013,'not the 24 Hz walk')
    return round(at)


def trajectory(trace,mode,generation,end):
    # Decode every individual published centre independently of the
    # phase log. A position missing on the camera turn fails the study.
    point=r'X=([-\d.]+) Y=([-\d.]+) Z=([-\d.]+)'
    legs=re.findall(rf'WILDS_WARREN key={KEY} id={EVENT} phase=(\d) clock=([\d.]+) '
                    rf'from={point} to={point} listen=([\d.]+) grazing=(\d)',trace)
    require(len(legs)==trace.count(f'WILDS_WARREN key={KEY} '),'missing leg data')
    first=next((i for i,p in enumerate(legs) if p[0]=='2'),0)
    require(first in (1,2,3) and all(l[0]=='1' for l in legs[:first]),'incomplete approach')
    start=tick(legs[first][1])
    seq={'Interrupt':'244','Withdraw':'2','Rear':'244','Block':'2424'}
    require(''.join(p[0] for p in legs[first:])==seq[mode],'unexpected chamber history')
    last_hop=list(map(float,legs[first-1][2:8]))
    ax,ay=last_hop[3]-last_hop[0],last_hop[4]-last_hop[1]
    turn=math.atan2(abs(ax*OUT[1]-ay*OUT[0]),-ax*OUT[0]-ay*OUT[1])
    starts={}
    before=start-1
    for i,row in enumerate(legs[first:]):
        phase,at=row[0],tick(row[1])
        x,y,z,a,b,c,listen,grazing=map(float,row[2:])
        require(before<at<end and listen==grazing==0.,'unexpected motion')
        before=at
        require(abs(z-plane(x,y))<.005 and abs(c-plane(a,b))<.005,'endpoints on another surface')
        origin=station(x,y)
        goal=INSIDE if phase=='2' else FRONT
        require(abs(station(a,b)-goal)<.01,'wrong end')
        lead=.12+.26*turn/math.pi if not i else .26
        starts[at]=origin,goal,lead
    tag=f'key={KEY} generation={generation} '
    stops=re.findall(r'WILDS_(?:EXIT_HOLD|STEP_STOP) '+tag+r'(?:phase=4 )?previous=([\d.]+) clock=([\d.]+)',trace)
    require(len(stops)==int(mode!='Withdraw'),'stop count')
    stop=-1
    if stops:
        prev,stop=map(tick,stops[0])
        require(prev==stop-1 and start<stop<end and stop not in starts,'missed stop frame')

    prefix=f'WILDS_PATH kind=5 id={MEMBER} '
    rows=re.findall(prefix+r'time=([\d.]+) xyz=([-\d.]+),([-\d.]+),([-\d.]+) valid=1 effort=([\d.]+)',trace)
    require(len(rows)==trace.count(prefix),'invalid presentation')
    samples=[(tick(p[0]),*map(float,p[1:])) for p in rows if tick(p[0])>=start]
    require(start+24<end<=start+24*44 and
            [p[0] for p in samples]==list(range(start,end)),'missing or duplicate member samples')
    at=FRONT
    lift=0.
    residual=height=peak=lateral=0.
    seated=0
    for t,x,y,z,effort in samples:
        if t in starts:
            origin,goal,delay=starts[t]
            require(abs(origin-at)<.012 and lift<.001,'redirected before feet planted')
            take=t/24.+delay
            duration=.43
            initial=0.
        elif t==stop:
            # Preserve the last accepted position AND its partial lift.
            # The stopped pose then lowers in place over .12 seconds.
            origin=goal=at
            take=t/24.
            duration=.12
            initial=lift
            if mode=='Interrupt':
                require(abs(at-INSIDE)<.01 and lift==0.,'left pocket during the turn')
            else:
                require(6.<=FRONT-at<=10. and lift>0.,'not late in the bound')
        phase=min(1.,max(0.,(t/24.-take)/duration))
        advance=phase**2*(3.-2.*phase)
        at=origin+(goal-origin)*advance
        lift=initial*(1.-advance) if origin==goal else 1.56*4.*phase*(1.-phase)
        reported=station(x,y)
        lateral=max(lateral,abs((x-LIP[0])*OUT[1]-(y-LIP[1])*OUT[0]))
        residual=max(residual,abs(at-reported))
        height=max(height,abs(z-plane(x,y)-PIVOT-lift))
        peak=max(peak,lift)
        require(abs(effort-lift/13.)<.00055,'unexpected effort')
        if abs(reported-INSIDE)<.01 and lift==0.:seated+=1
    require(residual<.02 and height<.012 and seated>=24 and
            abs(at-(INSIDE if mode=='Withdraw' else FRONT))<.01 and lift==0.,'motion or final support')
    return len(samples),seated,residual*10.,lateral*10.,height*10.,peak*10.


def installed(data,mode,generation):
    # Bind both late obstruction cases to the same physical transaction.
    # An unrelated 451 transaction must not stand in for that rabbit.
    source=only(rf'WILDS_COVER begin={generation} source=(\d+) ',data)
    live.check_exteriors(data,str(generation))
    require(0<int(source)<generation,'generation order')
    order=[rf'WOODLAND_FOOTING ok=1 generation={generation} event=0 tier=-?\d+ part=-?\d+ '
           r'logs=6 arches=3 sheets=24 rails=378 datums=66 pads=144 air=18 stops=66 walls=110 ',
           rf'WILDS_CHAMBER key={KEY} event={EVENT} generation={generation} instance=\d+ turn_cm=23 rear_cm=103\.841\b',
           rf'WILDS_COVER begin={generation} source={source} digest=845b1ddb receipt={live.STAMP} residents=3\b',
           rf'WOODLAND_BODY installed=1 version=3303 source={source} generation={generation} stamp={live.STAMP}\b',
           rf'WILDS_VISIT app=[a-fA-F0-9]{{32}} world=[a-fA-F0-9]{{32}} key={KEY} member={MEMBER} '
           rf'site={EVENT} parent={TREE} generation={generation}\b',
           rf'WILDS_WALK start={KEY} mode={mode} generation={generation} ',
           rf'WILDS_COVER end={generation} residents=3 ',
           rf'WOODLAND_RETIRE generation={generation} requested=1 empty=1\b']
    cursor=0
    for pattern in order:
        hits=list(re.finditer(pattern,data))
        require(len(hits)==1 and hits[0].start()>=cursor,'missing, repeated or out of order '+pattern)
        cursor=hits[0].end()
    chambers=re.findall(rf'WILDS_CHAMBER key=(\d+) event=(\d+) generation={generation} instance=(\d+) turn_cm=23 rear_cm=([\d.]+)',data)
    require({int(k) for k,_,_,_ in chambers}==set(walk.KEYS['Wildwood']) and
            len({i for _,_,i,_ in chambers})==3 and
            all(90.<=float(d)<=118. and re.search(rf'WILDS_MOUTH id={e} tree=\d+ key={k} ',data)
                for k,e,_,d in chambers),'unregistered companion arch')
    require(data.count('WILDS_CHAMBER key=')==3 and data.count('WOODLAND_BODY ')==1 and
            data.count('WOODLAND_FOOTING ')==1,'foreign transaction')


def check(text):
    require('LogExit: Exiting.' in text and not re.search(
        r'WILDS_WALK reject|WILDS_WALK stop=(?!pass)|Fatal error|Ensure condition|: Error:|REGION_REJECT',text),
        'failed run')
    areas=text.split('VALLEY_GENESIS recipe=8')[1:]
    require(1<=len(areas)<=2,'not the private Wildwood route')
    results=[]
    for data in areas:
        mode=only(rf'WILDS_WALK start={KEY} mode=(\w+) ',data)
        require(mode in ('Interrupt','Withdraw','Block','Rear'),'unknown trial')
        generation=walk.visit(data,KEY,mode,'Wildwood')
        if mode in ('Block','Rear'):
            require(len(areas)==1,'unrelated visits')
            walk.verify(text,'Wildwood',KEY,mode)
        else:
            live.installation(data,3303)
        installed(data,mode,generation)
        final=tick(only(rf'WILDS_WALK stop=pass key={KEY} clock=([\d.]+)',data))
        trace=data.split(f'WILDS_WALK start={KEY} ')[1].split('WILDS_WALK stop=pass')[0]
        if mode=='Interrupt':TestDeparture.hold(trace,KEY,generation)
        result=trajectory(trace,mode,generation,final)
        results.append((mode,generation,*result))
    modes=[r[0] for r in results]
    require(modes in (['Interrupt','Withdraw'],['Withdraw'],['Block'],['Rear']),'mode order')
    if len(areas)==2:
        require(results[1][1]>results[0][1],'recycled generation')
    return results


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('logs',nargs='+',type=Path)
    for path in parser.parse_args().logs:
        print(path.name,'mode, generation, samples, pocket samples, along/across/height errors mm, peak lift mm')
        for row in check(path.read_text(errors='replace')):
            print(*row)
