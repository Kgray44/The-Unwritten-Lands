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
    settle,window_size=(120,180) if uncapped else (SETTLE,WINDOW)
    for name,n in sites.items():
        # Native screenshots occur at +55. Wait 30 frames after teleport and
        # finish before screenshot; the control save at +20 is excluded.
        window=rows[n+settle:n+settle+window_size]
        if len(window)!=window_size:raise ValueError(f'Incomplete {name} sampling window')
        if any(re.search(r'Cmd: (Shot|Input\.)',row[0]) for row in window if row):raise ValueError('View or photo changed inside measurement window')
        times={k:summary(sample(header,window,k)) for k in TIMES if k!='FrameTime'}
        gauges={k:summary(sample(header,window,k)) for k in GAUGES}
        passes={k:summary(sample(header,window,k)) for k in header if k.startswith('GPU/') and re.search(r'Shadow|BasePass|Reflection|Lumen|Nanite',k,re.I)}
        frame=None
        if uncapped:
            v=sample(header,window,'FrameTime')
            if len(v)!=window_size:raise ValueError('Incomplete actual frame timing')
            # 24 frames is inadequate for a per-site 1% low; aggregate only.
            frame={'mean_fps':1000*len(v)/sum(v),'over_50ms':sum(t>50 for t in v)}
        report[name]={'timings_ms':times,'gauges':gauges,'gpu_passes':passes,'uncapped_frames':frame}
    aggregate=[row for n in sites.values() for row in rows[n+settle:n+settle+window_size]]
    frame=None
    if uncapped:
        v=sample(header,aggregate,'FrameTime');n=len(v);slow=(n+99)//100
        if n!=window_size*len(SITES):raise ValueError('Incomplete aggregate frame measurements')
        frame={'samples':n,'mean_fps':1000*n/sum(v),'one_percent_low_fps':1000*slow/sum(sorted(v)[-slow:]),'over_50ms':sum(t>50 for t in v)}
    return {'sites':report,'aggregate_uncapped_frames':frame}

def read(path):
    with path.open(encoding='utf-8-sig',errors='replace',newline='') as stream:
        h,r,c=capture(stream)
    if any(not c[k] for k in ('gpu','gpudriver','rhiname','engineversion')):raise ValueError('Incomplete renderer identity')
    return h,r,c

def uncapped_route(twin):
    # Real screenshot-free timing, longer dwell than fixed-step capture route.
    # A runner must separately prove no FPS cap, no VSync and the exact same
    # renderer/settings/profile before asking compare() for uncapped metrics.
    commands=['205:Genesis.BookRoute LanternValleys','410:Genesis.BookRoute '+('LanternTwin' if twin else 'LanternControl'),'700:Genesis.BookRoute LanternResume']
    commands.extend(f'{1400+i*340}:Genesis.BookRoute LanternSite{name}' for i,name in enumerate(SITES))
    return ','.join(commands)


def verify_uncapped_log(path):
    text=path.read_text(errors='replace')
    lines=re.findall(r'LogInit: Command Line:\s*(.*)',text)
    if len(lines)!=1:raise ValueError('Missing exact native command line')
    line=lines[0]
    if re.search(r'(?:^|\s)-(?:fps(?:=|\s)|deterministic(?:\s|$)|fixedtimestep(?:\s|$)|benchmark(?:\s|$))',line,re.I):
        raise ValueError('Fixed or capped native clock')
    if not re.search(r'(?i)\bt\.MaxFPS\s+0\b',line) or not re.search(r'(?i)\br\.VSync\s+0\b',line):
        raise ValueError('No explicit uncapped rendering settings')
    settings=re.findall(r'LANTERN_CLOCK name=(\w+) cap=([-+\d.]+) vsync=(-?\d+) fixed=(\d+) benchmark=(\d+)',text)
    if tuple(x[0] for x in settings)!=SITES or any(float(row[1])!=0 or any(int(v)!=0 for v in row[2:]) for row in settings):raise ValueError('Missing actual per-site uncapped clock settings')
    if 'LogExit: Exiting.' not in text or 'Fatal error' in text or '\n' not in text:
        raise ValueError('Unfinished native run')
    if 'Cmd: Shot' in text or re.search(r'\bGenesis.BookRoute Frame\b',line):
        raise ValueError('Screenshot work contaminates uncapped route')
    match=re.search(r'GENESIS_BUILD Build (\d+) revision=(\w+)',text)
    if not match:raise ValueError('Missing exact game build identity')
    return match.groups()


def compare(control,twin,*,uncapped_logs=None):
    h,r,c=read(control);j,s,d=read(twin)
    if c!=d:raise ValueError('Renderer and hardware metadata mismatch')
    uncapped=uncapped_logs is not None
    if uncapped and verify_uncapped_log(uncapped_logs[0])!=verify_uncapped_log(uncapped_logs[1]):raise ValueError('Unmatched exact game build')
    return {'status':'PAIRED NATIVE UNCAPPED FRAME/SCOPE MEASUREMENTS' if uncapped else 'PAIRED NATIVE SCOPE MEASUREMENTS; FIXED-STEP, NOT FPS',
            'context':c,'control':windows(h,r,uncapped=uncapped),'twin':windows(j,s,uncapped=uncapped),
            'profile_sha256':{'control':hashlib.sha256(control.read_bytes()).hexdigest(),'twin':hashlib.sha256(twin.read_bytes()).hexdigest()},
            'limitations':['No invented zero-value/missing timing counters','GPU pass scopes may overlap; do not sum','Actual uncapped FPS and 1% lows require separate screenshot-free physical runs'] if not uncapped else ['Matched native route samples; GPU pass scopes may overlap; 1% low is slowest 1% across 12 windows, not entire game']}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('control',type=Path);p.add_argument('twin',type=Path);p.add_argument('--out',type=Path);p.add_argument('--uncapped-logs',nargs=2,type=Path);a=p.parse_args()
    data=json.dumps(compare(a.control,a.twin,uncapped_logs=a.uncapped_logs),indent=2,allow_nan=False)
    if a.out:a.out.write_text(data)
    else:print(data)
