"""Join the two dry routes, ground plants and wind on one living 101 / fallen 451 pair."""
from collections import Counter
from pathlib import Path
import re
import runpy
import sys
import InstalledWalk as walk

view=runpy.run_path(str(Path(__file__).resolve().parents[1]/'Verdant/Zephyr/StormView.py'))
require=walk.require


def check(log):
    require('Log file closed,' in log and 'LogExit: Exiting.' in log and
            not re.search(r'Fatal error|Ensure condition|: Error:',log),'incomplete visit')
    lines=log.splitlines()
    def records(name):
        for i,line in enumerate(lines):
            if name+' ' in line:
                raw=line.split(name+' ',1)[1].split()
                row=dict(token.split('=',1) for token in raw)
                require(len(raw)==len(row),'duplicate field')
                yield i,row
    (birth,body),=records('WOODLAND_BODY')
    (done,retire),=records('WOODLAND_RETIRE')
    g=int(body['generation'])
    walk.pine(log,[(int(body['source']),g,0)],spring=True,single=True)
    air=view['check'](log,pine=True)
    (end,totals),=records('STORM_PLANTS')
    rows=list(records('STORM_PLANT'))
    require(0<len(rows)<=128 and birth<end<done and retire['empty']==retire['requested']=='1' and
            int(retire['generation'])==g==int(totals['generation']) and totals['current']=='1' and
            all(int(totals[k])==len(rows) for k in ('requested','received','verified')),'plant lifetime')
    for i,p in rows:
        require(birth<i<end and p['event']=='9537249463941399647' and int(p['generation'])==g and
                int(p['parent'])>0 and int(p['id'])>0 and int(p['code']) in (411,412,413,414,503,504) and
                all(int(p[k])>=0 for k in ('item','slot','row')) and 0<=float(p['distance_m'])<=4. and
                0<float(p['gap_mm'])<100000 and 0<=float(p['sun'])<=1 and 0<=float(p['wetness'])<=1,
                'wrong plant or support')
    for keys in [('id',),('slot','item'),('slot','row')]:
        require(len({tuple(p[k] for k in keys) for _,p in rows})==len(rows),'duplicate plant')
    ids=sorted((p['id'],p['code'],p['parent'],p['distance_m'],p['sun']) for _,p in rows)
    return ids,air


def pair(stock,reverse):
    first=check(stock)
    second=check(reverse)
    require(first[0]==second[0],'different plant community')
    def field(log,control):
        require(log.count('ZEPHYR_CONTROL reversed=1')==control,'wrong wind control')
        if control:
            require(log.index('ZEPHYR_CONTROL reversed=1')<log.index('WOODLAND_VIEW '),'late reversal')
        poses=re.findall(r'(?:REGION_SITE |RIDGE_EYE |WOODLAND_VIEW )[^\r\n]+',log)
        world,=re.findall(r'STORM_PLANTS world=([A-F0-9]+) ',log)
        rows=[dict(v.split('=') for v in r.split()) for r in re.findall(r'ZEPHYR_STORM ([^\r\n]+)',log)]
        require(len(rows)>=1600,'missing air data')
        wind=float(rows[0]['cross'])
        require(abs(wind)>.12,'still air')
        change=0
        for row in rows[:1600]:
            neg,pos,hits=(int(row[k]) for k in ('neg','pos','lee'))
            require(abs(float(row['cross'])-wind)<.00001 and min(neg,pos)>=0 and
                    neg+pos==hits and (neg if wind>0 else pos)==0 and
                    0<=float(row['peak'])<=1 and (float(row['peak'])>0)==(hits>0),'inconsistent shelter')
            change+=hits
        return poses,world,wind,change
    a,w,x,n=field(stock,0)
    b,v,y,m=field(reverse,1)
    require(w!=v and a==b and abs(x+y)<.00001,'unmatched views, profile or wind')
    print('paired wind and sheltered updates',x,n,y,m)
    if not n or not m:
        print('Shelter reversal unconfirmed')
    return first,second


if __name__=='__main__':
    logs=[Path(f).read_text(encoding='utf-8-sig',errors='replace') for f in sys.argv[1:]]
    results=pair(*logs) if len(logs)==2 else [check(log) for log in logs]
    require(len(results) in (1,2),'supply one or two complete visits')
    for ids,air in results:
        require(ids==results[0][0],'different plant community')
        print('plants',Counter(p[1] for p in ids),'sun range',min(p[4] for p in ids),max(p[4] for p in ids))
        print('air',air)
