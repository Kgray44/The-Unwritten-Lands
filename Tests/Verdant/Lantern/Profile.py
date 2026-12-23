"""Compare actual UE CSV scope timings in matched Lantern site windows.

Fixed-step qualification captures are deliberately NOT uncapped FPS evidence.
In screenshot-free, uncapped profiles frame intervals may be reported only with
an explicit proof of matching capture parameters and no imposed FPS cap.
Keep raw private profiles and asset paths local.
"""
from pathlib import Path
import argparse,hashlib,json,math,re,sys
sys.path.insert(0,str(Path(__file__).resolve().parents[3]/'Tools'))
from FrameAudit import capture,summary,TIMES,GAUGES

SITES=('Spawn','Ground','Dense','Edge','Clearing','Bend','Bank','Rock','RockLow','RockHigh','High','Offtrail')
WINDOW=24
SETTLE=30

def landmarks(rows):
    found={}
    for n,row in enumerate(rows):
        if not row: continue
        for name in re.findall(r'Cmd: Genesis\.BookRoute LanternSite(\w+)',row[0]):
            if name in SITES and name not in found:found[name]=n
    if tuple(found)!=SITES:raise ValueError(f'Missing or out-of-order native site events: {list(found)}')
    return found

def sample(header,rows,key):
    if header.count(key)!=1:return []
    i=header.index(key); values=[]
    for row in rows:
        if len(row)<=i or not row[i]:continue
        n=float(row[i]);
        if not math.isfinite(n) or n<0:raise ValueError(f'Invalid {key}')
        # Missing UE scope values can be zero; don't fabricate zero-cost data.
        if n>0:values.append(n)
    return values

def windows(header,rows,*,uncapped=False):
    sites=landmarks(rows); report={}
    for name,n in sites.items():
        # Native screenshots occur at +55. Wait 30 frames after teleport and
        # finish before screenshot; the control save at +20 is excluded.
        window=rows[n+SETTLE:n+SETTLE+WINDOW]
        if len(window)!=WINDOW:raise ValueError(f'Incomplete {name} sampling window')
        if any(re.search(r'Cmd: (Shot|Input\.)',row[0]) for row in window if row):raise ValueError('View or photo changed inside measurement window')
        times={k:summary(sample(header,window,k)) for k in TIMES if k!='FrameTime'}
        gauges={k:summary(sample(header,window,k)) for k in GAUGES}
        passes={k:summary(sample(header,window,k)) for k in header if k.startswith('GPU/') and re.search(r'Shadow|BasePass|Reflection|Lumen|Nanite',k,re.I)}
        frame=None
        if uncapped:
            v=sample(header,window,'FrameTime')
            if len(v)!=WINDOW:raise ValueError('Incomplete actual frame timing')
            # 24 frames is inadequate for a per-site 1% low; aggregate only.
            frame={'mean_fps':1000*len(v)/sum(v),'over_50ms':sum(t>50 for t in v)}
        report[name]={'timings_ms':times,'gauges':gauges,'gpu_passes':passes,'uncapped_frames':frame}
    aggregate=[row for n in sites.values() for row in rows[n+SETTLE:n+SETTLE+WINDOW]]
    frame=None
    if uncapped:
        v=sample(header,aggregate,'FrameTime');n=len(v);slow=(n+99)//100
        if n!=WINDOW*len(SITES):raise ValueError('Incomplete aggregate frame measurements')
        frame={'samples':n,'mean_fps':1000*n/sum(v),'one_percent_low_fps':1000*slow/sum(sorted(v)[-slow:]),'over_50ms':sum(t>50 for t in v)}
    return {'sites':report,'aggregate_uncapped_frames':frame}

def read(path):
    with path.open(encoding='utf-8-sig',errors='replace',newline='') as stream:
        h,r,c=capture(stream)
    if any(not c[k] for k in ('gpu','gpudriver','rhiname','engineversion')):raise ValueError('Incomplete renderer identity')
    return h,r,c

def compare(control,twin):
    h,r,c=read(control);j,s,d=read(twin)
    if c!=d:raise ValueError('Renderer and hardware metadata mismatch')
    return {'status':'PAIRED NATIVE SCOPE MEASUREMENTS; FIXED-STEP, NOT FPS',
            'context':c,'control':windows(h,r),'twin':windows(j,s),
            'profile_sha256':{'control':hashlib.sha256(control.read_bytes()).hexdigest(),'twin':hashlib.sha256(twin.read_bytes()).hexdigest()},
            'limitations':['No invented zero-value/missing timing counters','GPU pass scopes may overlap; do not sum','Actual uncapped FPS and 1% lows require separate screenshot-free physical runs']}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('control',type=Path);p.add_argument('twin',type=Path);p.add_argument('--out',type=Path);a=p.parse_args()
    data=json.dumps(compare(a.control,a.twin),indent=2,allow_nan=False)
    if a.out:a.out.write_text(data)
    else:print(data)
