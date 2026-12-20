"""Check one editor crossing and its actual screenshots. This grants no habitat."""
import argparse
import hashlib
from pathlib import Path
import re
import struct
import PineCrossing as pine
import PineGlade as glade

require=glade.require


def commands(detail,returning=False):
    base=glade.view['commands']()
    end='1820:Genesis.BookRoute RidgeEye'
    require(base.count(end)==1,'changed storm route')
    stop=(1811 if detail else 1699) if returning else (1711 if detail else 1667)
    return base.replace(end,''.join(f'{i}:Shot,' for i in range(1605,stop))+end)


def path_samples(rate):
    pin={24:'d51508c3b569cb835e4918f1bd37d7f1cfdd5d88',60:'ca8aeac011bde4d947320924a1313790262e6842'}
    data=(Path(__file__).resolve().parents[2]/'Local/Fauna'/f'PineReturn-147.{rate}frames').read_bytes()
    require(hashlib.sha1(data).hexdigest()==pin[rate] and data.startswith(pine.crossing(rate)),'return tape')
    return list(struct.iter_unpack('<I10f',data))


def inspect_return(log,rows,samples,rate,generation):
    def table(label):
        found={}
        for f,line in re.findall(r'\]\[\s*(\d+)\]LogTemp: Display: '+label+r' ([^\r\n]+)',log):
            fields=line.split()
            item=dict(token.split('=',1) for token in fields)
            require(len(fields)==len(item),'duplicate field in '+label)
            i=int(item['frame'])
            require(i not in found and 0<=i<len(rows) and item['generation']==generation
                    and int(f)==int(re.search(r'\]\[\s*(\d+)\]',rows[i])[1]),'stale or repeated '+label)
            found[i]=item
        return found
    require('PINE_RETURN ' not in log and log.count('PINE_BANK ')==1 and
            'PINE_BANK generation='+generation+' ' in log,'missing bank view')
    require(log.count('PINE_TREE ')==1 and
            f'PINE_TREE generation={generation} parent=876185976927 item=255 display=SM_Canopy_Saddle' in log,
            'wrong visible tree')
    require(log.count('PINE_DRAFT_BIND ')==1 and
            f'PINE_DRAFT_BIND generation={generation} source={pine.RETURN_PIN[1]} frames={len(samples)}' in log,
            'wrong imported study')
    skin=table('PINE_SKIN')
    grips=table('PINE_GRIP')
    start=38 if rate==24 else 95
    require(list(skin)==list(range(start,len(samples))) and len(set(s['count'] for s in skin.values()))==1
            and int(skin[start]['count'])==2150,'skin sequence')
    require(list(grips)==[i for i,q in enumerate(samples) if q[0]==10] and len(grips)>1 and
            len(set(g['item'] for g in grips.values()))==1,'missing standing contacts')
    floor=[float(s['floor_mm']) for s in skin.values()]
    near=[]
    for g in grips.values():
        paw=list(map(float,g['paw_mm'].split(',')))
        require(len(paw)==4 and int(g['near'])>=4 and int(g['item'])==255,'missing paws')
        near.extend(paw)
    require(all(0<=x<1000 for x in floor) and all(0<x<1.1 for x in near),'contact review required')
    require(max(max(near[k::4])-min(near[k::4]) for k in range(4))<.01,'sliding at rest')
    print('Return skin',skin[start]['count'],'minimum floor mm',min(floor),'grip range mm',min(near),max(near))


def check(log,folder,detail,returning=False):
    ids,_=glade.check(log)
    args,=re.findall(r'LogInit: Command Line: (.+)',log)
    require({'-PineGladeMotion','-PineGlade','-PineSpring','-PineWindfall','-fps=24',
             '-RenderOffscreen','-unattended','-BookRoute'}<=set(args.split()) and
            ('-PineGladeDetail' in args.split())==detail,'different study')
    require(('-PineReturn' in args.split())==returning,'wrong route')
    ready,=re.finditer(r'PINE_READY generation=(\d+) start=(\d+)',log)
    plants,=re.finditer(r'STORM_PLANTS world=\w+ generation=(\d+) ',log)
    require(ready[1]==plants[1] and len(ids)==22,'stale survey')
    rate=60 if detail else 24
    samples=path_samples(rate) if returning else list(struct.iter_unpack('<I10f',pine.crossing(rate)))
    rows=[line for line in log.splitlines() if 'PINE_PREVIEW ' in line]
    require(len(rows)==len(samples) and ready.start()<plants.start()<log.index(rows[0])
            and log.index(rows[-1])<log.index('WOODLAND_RETIRE '),'missing frame or expired scene')
    # Engine prefixes wrap after 1000 frames. Match only the crossing burst.
    burst=log[log.index(rows[0]):log.index('REGION_SITE name=StormRight')]
    captures={}
    for frame,number in re.findall(r'\]\[\s*(\d+)\].*Tracing Screenshot "ScreenShot(\d+)" taken with size: 1280 x 720',burst):
        captures.setdefault(int(frame),[]).append(int(number))
    seen=set()
    for i,(line,(action,t,*_)) in enumerate(zip(rows,samples,strict=True)):
        frame=int(re.search(r'\]\[\s*(\d+)\]',line)[1])
        fields=dict(token.split('=') for token in line.split('PINE_PREVIEW ')[1].split())
        require(frame==(int(ready[2])+i)%1000 and fields['event']=='9537249463941399647'
                and fields['generation']==ready[1] and int(fields['plants'])==len(ids)
                and int(fields['frame'])==i and int(fields['action'])==action
                and abs(float(fields['phase'])-t)<.000002,'mismatched playback')
        require(captures.get(frame)==[10+i],'missing or ambiguous shot')
        raw=(folder/f'ScreenShot{10+i:05}.png').read_bytes()
        require(raw.startswith(b'\x89PNG\r\n\x1a\n') and struct.unpack_from('>II',raw,16)==(1280,720),'bad screenshot')
        seen.add(hashlib.sha256(raw).digest())
    require(len(seen)==len(rows),'duplicate shot')
    if returning:inspect_return(log,rows,samples,rate,ready[1])
    return ids


if __name__=='__main__':
    opt=argparse.ArgumentParser(description=__doc__)
    opt.add_argument('--detail',action='store_true')
    opt.add_argument('--returning',action='store_true')
    opt.add_argument('--check',nargs=2,type=Path,metavar=('LOG','SHOTS'))
    opts=opt.parse_args()
    if opts.check:
        source,shots=opts.check
        community=check(source.read_text(encoding='utf-8-sig',errors='replace'),shots,opts.detail,opts.returning)
        print('PASS','return' if opts.returning else 'crossing',(190 if opts.detail else 77) if opts.returning else (95 if opts.detail else 38),'frames and',len(community),'neighbours')
    else:
        print(commands(opts.detail,opts.returning))
