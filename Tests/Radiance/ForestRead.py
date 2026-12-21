"""Read actual UE views. Never infer a new eye from the command-line selection."""
import argparse
import json
from pathlib import Path
import re
from statistics import median
from HighwoodMatrix import verify
from HighwoodSun import protection,photo
from ReadShelter import capture, matched, SHOTS, pixels


def fields(log,marker):
    for line in re.findall(marker+r" ([^\r\n]+)",log):
        yield {k:float(v) for k,v in re.findall(r"\b(\w+)=([+\-0-9.eE]+)(?=\s|$)",line)}


def read(root,key):
    path=root/"Evidence"/f"Height179{key}.log"
    log=path.read_text(encoding="utf8",errors="replace")
    assert "LogExit: Exiting" in log and not re.search("Ensure condition failed|Fatal error|: Error:",log)
    assert "HIGHWOOD_READY revision=1 tops=3608 base=8594" in log and "WOODLAND_SEATS total=8922 missing=0" in log
    assert "RADIANCE_DEVICE allowed=1 requested=1 enabled=1 sun=0 lumen=1 lighting=0 fog=0 safe=0" in log
    assert re.search(r"RADIANCE_SUN requested=0 actual=0 samples=-?\d+ fog=0",log)
    trees=re.findall(r"(?:AGE_ROW arm=5|HIGHWOOD_ROW) .*",log)
    angles=re.findall(r"LIFT_AIM pos=(.*)",log)
    assert len(trees)==12530
    eye={int(s['f']):s for s in fields(log,'WOOD_FOREST_EV')}
    grid={int(s['source']):s for s in fields(log,'WOOD_SAMPLE')}
    pp=list(fields(log,'WOOD_PP'))
    assert pp and all(p['leak']==0 and p['trace']==p['hw']==p['gi']==1 for p in pp if p["f"]>940)
    view={int(n):(j,float(b),float(e),float(l)) for n,j,b,e,l in re.findall(
        r"RAD_VIEW f=(\d+) .*?primary=0,0,1600,900 .*?jitter=(\S+) .*?evBias=([.\d-]+) exposure=([.\d]+) luminance=([.\d]+) hdr=0 ",log)}
    if eye:
        check=[k for k in eye if 980<=k<1445]
        ages=[k-eye[k]['source'] for k in check if eye[k]['valid']]
        print(key,len(ages),'valid of',len(check),'grid delay', min(ages),median(ages),max(ages))
        assert len(ages)>.85*len(check)
        for u in fields(log,'WOOD_ADAPT'):
            assert u['gamma']==1 and u['method']==9
        if 'range' in eye[check[0]]:
            recorded={int(f):float(x) for f,x in re.findall(r'WOOD_PP f=(\d+) hist=([-0-9.]+),20.00 ',log)}
            pairs=set(eye)&set(recorded)
            assert len(pairs)>40
            for f in pairs:
                assert abs(recorded[f]+10+6*eye[f]['range'])<.011, (f,recorded[f],eye[f]['range'])
            print(key,'extended',sum(s['range']>0 for s in eye.values()),'min histogram',min(recorded.values()))
        for k,s in eye.items():
            assert 0<=s['base']<=3 and 0<=s['deep']<=1 and abs(s['ev']-s['base']-s['deep'])<.00003
            if s['valid']:
                assert 0<k-s['source']<=10 and s['source'] in grid
                assert abs(s['pre']/grid[s['source']]['pre']-1)<.001
            if s['extra']>.001:
                assert s['base']>=2.78 and s['valid'] and s['day']>.86 and s['elevation']>.13
            if k>=940 and k in view:
                # Base camera bias is +1 with default daylight trim of -0.5 times sun.
                assert abs(view[k][1]-(1-.5*s['day'])-s['ev'])<.001, (k,view[k],s)
    folder=root/"Tests"/f"BookRoute-Height179{key}"/"Saved/Screenshots/WindowsEditor"
    return log,trees,angles,view,eye,grid,folder


def show(eye,view,frames):
    for k in frames:
        if k not in eye:
            print(k,'no eye',view.get(k))
            continue
        r=eye[k]
        print(k,*(round(r[q],5) for q in ('base','deep','normal','extra','scene','cover','ahead','elevation','dark','open','lit','ground','centre')),round(view[k][2],1))


def walk(root,key):
    log,trees,angles,view,eye,grid,folder=read(root,key)
    if eye:
        show(eye,view,SHOTS)
    run=verify(root,capture(root,"Height179Cache")[0],key)
    if eye:
        assert all(k in eye for k in range(940,2841))
        run['stops']=[eye[k] for k in SHOTS]
        run['course']=[[eye[k]['base'],eye[k]['deep']] for k in range(940,2841)]
        run['sun']={j:protection(photo(root,key,j),photo(root,'Cache',j)) for j in [0,2,9,12,17,18,20,25]}
        print('protected',[(j,eye[SHOTS[j]]['ev'],row[4]) for j,row in run['sun'].items()])
    run['regions']={}
    for i in (8,10,24):
        rows=[grid[f] for f in grid if SHOTS[i]-24<=f<=SHOTS[i]]
        if rows:
            run['regions'][i]={p:median(r[p] for r in rows) for p in ('trunk50','trunk90','grass50','grass90','gap90')}
            print(i,run['regions'][i])
    return run


def journey(root,keys):
    answer={}
    prior=None
    for key in keys:
        log,trees,angles,view,eye,grid,folder=read(root,key)
        lens=[s for s in re.findall(r"RAD_LENS (f=.*)",log) if 928<=int(s.split()[0][2:])<=1791]
        frames=range(928,1792)
        assert len(angles)==77 and len(lens)>30
        assert [p.name for p in sorted(folder.glob("ScreenShot*.png"))]==[f"ScreenShot{i:05d}.png" for i in range(len(frames))]
        stamp=[view[i][0] for i in frames]
        if prior is not None:
            assert matched(prior[0],(trees,angles,lens)) and prior[1]==stamp
        prior=((trees,angles,lens),stamp)
        assert all(i in eye for i in frames) if eye else max(view[i][1] for i in frames)<=3.501
        # Preserve actual bias, engine gain and the separated extra stop.
        answer[key]=[[round(view[i][1]-.5,4),round(view[i][2],2),eye[i]['deep'] if eye else 0] for i in frames]
        print(key,'arrival, 3s, 6s, 10s, 15s, sun, retreat, sprint')
        for i in (1086,1152,1224,1320,1440,1509,1707,1788):
            print(i,answer[key][i-928],pixels(folder/f'ScreenShot{i-928:05d}.png'))
        if eye:
            print('first extra',next((i for i in frames if eye[i]['deep']>.01),None))
            print('settled EV range',min(eye[i]['ev'] for i in range(1392,1441)),max(eye[i]['ev'] for i in range(1392,1441)))
    return answer


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("root",type=Path)
    parser.add_argument("keys",nargs="+")
    parser.add_argument("--mode",choices=("journey","walk","climate","sweep"),default="walk")
    parser.add_argument("--output",type=Path)
    args=parser.parse_args()
    if args.mode=="walk":
        payload={'frames':SHOTS,'runs':[walk(args.root,k) for k in args.keys]}
    elif args.mode=="journey":
        payload=journey(args.root,args.keys)
    else:
        payload={}
        for k in args.keys:
            log,trees,angles,view,eye,grid,folder=read(args.root,k)
            if args.mode=="climate":
                assert [s['slot'] for s in fields(log,"WOOD_FACE")]==[0,5,6,7,2,3,1,8,4]
                host={int(s['f']):s for s in fields(log,"MOTION_HOST")}
                assert [host[k]['kit'] for k in (1230,1340,1480)]==[0,4,0]
                assert 1340 not in eye and 1230 in eye and 1480 in eye
                assert any(1340<f<1480 and row['reset'] for f,row in eye.items())
                frames=[1230,1340,1480]+[1490+326*i+j for i in range(9) for j in (120,298)]
                assert frames[-1] not in eye and abs(view[frames[-1]][1]-1)<.001
            else:
                frames=[1440]+[1616+173*i for i in range(8)]
            assert len(list(folder.glob("ScreenShot*.png")))==8+len(frames)
            show(eye,view,frames)
            payload[k]=[dict(frame=f,reading=eye.get(f),engine=view[f],patch=pixels(folder/f"ScreenShot{j+8:05d}.png")) for j,f in enumerate(frames)]
    if args.output:
        args.output.write_text(json.dumps(payload,allow_nan=False),encoding="utf8")
