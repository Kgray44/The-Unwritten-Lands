"""One timing model for the performance, notation and individual SMFs."""
import csv, sys, mido, json
from collections import defaultdict
from pathlib import Path
import numpy as np

D=Path(sys.argv[1] if len(sys.argv)>1 else '01-Ink')
song=json.loads((D/'song.json').read_text(encoding='utf-8-sig'))
def read(name):
    with (D/name).open(encoding='utf-8-sig') as f:
        return list(csv.DictReader(f))
parts={int(r['id']):r for r in read('parts.csv')}
assert sorted(song['order'])==sorted(parts)
assert all(0<k<100 for k in parts)
bars=read('bars.csv')
B=np.array([float(b['start']) for b in bars])
L=[int(b['eighths'])*2 for b in bars[:-1]]
U=np.cumsum([0]+L).tolist()
assert np.all(np.diff(B)>0) and min(L)>0
tempo=np.rint(np.diff(B)*4e6/np.array(L)).astype(int).tolist()
def unit(t):
    return np.interp(float(t),B,U)
def stem(k):
    return f"{k:02}-{parts[k]['name'].replace(' ','-')}"
perf=defaultdict(list)
score=defaultdict(list)
# Rehearsal-wide expression rides sampled at fixed seconds, encoded into each part.
expression=[]
if (D/'expression.csv').exists():
    for mark in read('expression.csv'):
        tick=round(unit(mark['second'])*240)
        value=int(mark['cc11'])
        assert 0<=value<=127 and (not expression or tick>expression[-1][0])
        expression.append((tick,value))
events=read('events.csv')
for row in events:
    k,p,v=[int(row[x]) for x in ('part','midi','velocity')]
    a,b=[unit(row[x])*240 for x in ('start','stop')]
    assert k in parts and 0<=a<b<=U[-1]*240 and 0<v<128
    perf[k].append((round(a),round(b),p,v))
for k in parts:
    # Limit overlaps only within a single part and key. Keep each distinct attack.
    nxt={}
    groups=defaultdict(list)
    clean=[]
    for a,b,p,v in sorted(perf[k],reverse=True):
        b=min(b,nxt.get(p,b))
        assert a<b,(k,a,b,p)
        nxt[p]=a
        clean.append((a,b,p,v))
    perf[k]=sorted(clean)
    for a,b,p,v in perf[k]:
        u=round(a/240)
        while any(q[1]==p for q in groups[u]):
            u+=1
        groups[u].append((b/240,p,v))
    keys=sorted(groups)+[U[-1]]
    for u,w in zip(keys,keys[1:]):
        g=groups[u]
        length=max(1,round(float(np.median([x[0] for x in g])))-u)
        if parts[k]['clef']=='P':
            length=2
        elif length+1>=w-u and length>1:
            length=w-u
        elif length in (5,7) and u%6==0:
            length=6
        for _,p,v in g:
            score[k].append((240*u,240*min(w,u+length),p,v))

def smf(path,notes,ids):
    f=mido.MidiFile(type=1,ticks_per_beat=960)
    def track(name,messages):
        tr=f.add_track(name)
        last=0
        for t,_,msg in sorted(messages,key=lambda x:x[:2]):
            tr.append(msg.copy(time=t-last))
            last=t
        tr.append(mido.MetaMessage('end_of_track',time=U[-1]*240-last))
    M=mido.MetaMessage
    seq=[(0,0,M('key_signature',key=song['key']))]
    for i,d in enumerate(L):
        t=U[i]*240
        if i==0 or d!=L[i-1]:
            seq.append((t,0,M('time_signature',numerator=d//2,denominator=8,clocks_per_click=36)))
        if bars[i]['cue']:
            seq.append((t,1,M('marker',text=bars[i]['cue'])))
        seq.append((t,2,M('set_tempo',tempo=tempo[i])))
    track('Tempo and rehearsals',seq)
    for k in ids:
        r=parts[k]
        ch=int(r['channel'])-1
        seq=[] if ch==9 else [(0,0,mido.Message('program_change',channel=ch,program=int(r['program'])))]
        # A separate port for layers sharing a GM channel avoids voice stealing.
        port=sum(parts[z]['channel']==r['channel'] for z in parts if z<k)
        seq.insert(0,(0,-1,M('midi_port',port=port)))
        for tick,value in expression:
            seq.append((tick,1,mido.Message('control_change',channel=ch,control=11,value=value)))
        for a,b,p,v in notes[k]:
            seq.extend([(a,2,mido.Message('note_on',channel=ch,note=p,velocity=v)),
                        (b,1,mido.Message('note_off',channel=ch,note=p,velocity=0))])
        track(stem(k).replace('-',' '),seq)
    f.save(path)
if __name__=='__main__':
    (D/'Parts').mkdir(exist_ok=True)
    for name,data in [('Performance',perf),('Notation',score)]:
        smf(D/(name+'.mid'),data,parts)
        for k in parts:
            smf(D/'Parts'/(stem(k)+'-'+name+'.mid'),data,[k])
    print(len(events),'attacks in each export',len(L),'measures',B[-1],'seconds')
