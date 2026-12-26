"""Private signed terrain habitat analysis from an exact native route receipt.

The native World actor is at its canonical origin for the Wildwood comparison.
This portable sampler requires the actual signed terrain digest and source
producer. It does not infer native canopy shade or physical contact quality;
the native site probe records those independently on the next build.
"""
from pathlib import Path
import argparse,csv,io,json,subprocess

def review(receipt,exe):
    raw=json.loads(receipt.read_text(encoding='utf-8'))
    e=raw['evidence']
    if raw.get('status')!='PASS' or e.get('terrain')!=['8','845b1ddb','66049'] or e.get('producer')!=['8','1','54530107','845b1ddb']:
        raise ValueError('Expected verified exact native Wildwood baseline')
    sites=e['sites']
    if len(sites)!=12 or sites[0][0]!='Spawn' or sites[0][1].split(',')[:2]!=['0.000','0.000']:
        raise ValueError('Expected twelve canonical origin-referenced native stations')
    points=[]
    for name,xyz,*_ in sites:
        x,y,_=map(float,xyz.split(','))
        points.append((name,x*.01,y*.01))
    args=''.join(f'{name} {x:.6f} {y:.6f}\n' for name,x,y in points)
    proc=subprocess.run([str(exe.resolve())],input=args,text=True,check=True,capture_output=True)
    rows=list(csv.DictReader(io.StringIO(proc.stdout)))
    if len(rows)!=len(points) or [x['name'] for x in rows]!=[p[0] for p in points]:raise ValueError('Signed offline habitat sampler failed')
    return {'source_build':raw['id'],'source_revision':raw['sha'],'terrain_digest':'845b1ddb',
            'qualification':'PORTABLE SIGNED TERRAIN GEOMETRY AND ECOLOGY; NATIVE SHADE NOT MEASURED',
            'sites':[{k:(v if k=='name' else float(v)) for k,v in r.items()} for r in rows]}

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('receipt',type=Path);p.add_argument('sampler',type=Path);p.add_argument('--out',type=Path);a=p.parse_args()
    data=json.dumps(review(a.receipt,a.sampler),indent=2)
    if a.out:a.out.write_text(data,encoding='utf-8')
    else:print(data)
