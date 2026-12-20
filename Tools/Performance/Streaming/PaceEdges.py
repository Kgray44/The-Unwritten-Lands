"""Optional BookRoute TimedWalk join. Inputs are elapsed-time requests, poses are measured."""
import math
import re
import WildwoodPace as w

EVENT = r'CSVEvent "O11Walk(\d+)" \[Frame (\d+)\]'
require = w.require


def records(text,commands,clock,queries):
    expect=w.EDGES[:12]+list(enumerate(queries,900))+[(951,'Genesis.BookRoute TimedWalk')]
    require([(n,k.lower()) for n,k in commands]==[(n,k.lower()) for n,k in expect]
            and 'O11_WALK_REJECT' not in text,'Wrong menu, query, start or interrupted walk')
    match=list(re.finditer(EVENT,text))
    require([m[1] for m in match]==list('01234'),'Missing or reordered walk pulses')
    edges=[int(m[2]) for m in match]
    require(edges[0]==951 and edges[0]<edges[1] and edges[2]==edges[1]+1 and edges[2]<edges[3]<edges[4],
            'Unexpected pulse rows')
    markers=re.findall(r'\bO11_TRAVEL ([^\r\n]+)',text)
    require(len(markers)==len(match),'Missing pose')
    land=w.single(r'\bWOODLAND_INPUT id=([0-9A-F]{32}) restore=0\b',text)
    poses=[]
    for i,line in enumerate(markers):
        pairs=[s.split('=',1) for s in line.split()]
        item=dict(pairs)
        require(len(pairs)==len(item)==9 and item['visit']==land and int(item['row'])==edges[i]
                and int(item['step'])==i,'Mismatched clock, visit or pose')
        p=[float(x) for x in item['cm'].split(',')]
        ms,speed,yaw,pitch=[float(item[k]) for k in ('ms','speed','yaw','pitch')]
        require(len(p)==3 and all(math.isfinite(x) for x in [*p,ms,speed,yaw,pitch])
                and speed>=0 and item['first'] in ('0','1'),'Invalid pose')
        poses.append(dict(cm=p,ms=ms,speed=speed,yaw=yaw,pitch=pitch,first=item['first']=='1'))
    require(poses[0]['ms']==0 and all(a['ms']<b['ms'] for a,b in zip(poses,poses[1:])),'Broken elapsed clock')
    stamps={int(m[2]):clock(text,m.start())[0] for m in match}
    anchors=[(m.start(),int(m[2])) for m in match]
    return dict(edges=edges,poses=poses,stamps=stamps,anchors=anchors)


def verify(data,rows,dt):
    edges,poses=data['edges'],data['poses']
    observed=[(n,int(s)) for n,row in enumerate(rows,1) for s in re.findall(r'\bO11Walk(\d+)\b',row[0])]
    require(observed==list(zip(edges,range(5))) and edges[-1]<len(rows),'Truncated or shifted CSV pulses')
    require(all(dt[edges[0]-1:edges[-1]]) and all(v>0 for v in dt[edges[0]-1:edges[-1]]),
            'Missing frame inside movement')
    veto=[]
    # One 60 Hz step at 430 cm/s, plus 1 cm for reporting and integration.
    tolerance=430/60+1
    if poses[0]['first'] or poses[1]['first'] or not poses[3]['first'] or not poses[4]['first']:
        veto.append('perspective')
    if max(poses[i]['speed'] for i in (0,4))>1 or any(abs(poses[i]['speed']-430)>1 for i in (1,2,3)):
        veto.append('movement or stop')
    for i,step in ((1,128),(3,668),(4,859)):
        event=edges[i]
        wall=1000*(data['stamps'][event]-data['stamps'][edges[0]]).total_seconds()
        elapsed=math.fsum(dt[edges[0]-1:event-1])
        if (max(abs(v-step*1000/60) for v in (wall,elapsed,poses[i]['ms']))>1000/60+1
                or abs(poses[i]['ms']-wall)>2):
            veto.append('elapsed step '+str(i))
    # Allow acceleration. A stuck or warping pawn cannot establish matched travel.
    forward=poses[3]['cm'][0]-poses[0]['cm'][0]
    if not 4500<=forward<=4800 or abs(poses[3]['cm'][1]-poses[0]['cm'][1])>tolerance:
        veto.append('unexpected Wildwood travel')
    return dict(poses=poses,rows=edges,forward_cm=forward,withheld=veto)


def compare(a,b):
    veto=['stock '+s for s in a['withheld']]+['candidate '+s for s in b['withheld']]
    distances=[]
    for i,(x,y) in enumerate(zip(a['poses'],b['poses'],strict=True)):
        d=math.dist(x['cm'],y['cm'])
        distances.append(d)
        if (d>430/60+1 or x['first']!=y['first'] or abs(x['speed']-y['speed'])>1 or
                any(abs(math.remainder(x[k]-y[k],360))>.05 for k in ('yaw','pitch'))):
            veto.append('pose '+str(i))
    return dict(paired_position_error_cm=distances,withheld=veto)
