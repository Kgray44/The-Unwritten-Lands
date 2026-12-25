"""Exact OBJ source-side per-vertex root attribution for a future MeshDescription author.
Writes private CSV only when requested; no OBJ mutation or native import. UV0 untouched.
"""
import csv,hashlib,json,math,sys
from pathlib import Path
from BermudaTerrainSeatFixture import read_exact

def attributes(path):
    roots=read_exact(path); doc=json.loads(path.read_text()); obj=path.parent/doc['private_candidate']['filename']; pick=next(r for r in doc['results'] if r['seed']==318505603 and r['pitch_m']==.014)
    groups=[]; prev=False
    for line in obj.read_text().splitlines():
        if line.startswith('v '):
            if not prev:groups.append([])
            groups[-1].append(tuple(map(float,line.split()[1:])))
            prev=True
        else:prev=False
    assert len(groups)==len(roots)==762
    rows=[];vertex=0
    for i,(g,(rx,ry)) in enumerate(zip(groups,roots)):
        assert min(v[2] for v in g)==0 and max(v[2] for v in g)<=.152
        for x,y,z in g:
            assert math.hypot(x-rx,y-ry)<.10
            # UV1 holds root XY (metres, [-.25,.25]); UV2 holds real per-vertex root-relative height and stable normalized root ordinal.
            rows.append((vertex,i,rx,ry,z,(i+.5)/762.));vertex+=1
    assert vertex==10336 and sum(1 for p in rows if p[4]==0)>=762
    assert len(set(r[1] for r in rows))==762
    return rows
if __name__=='__main__':
    rows=attributes(Path(sys.argv[1])); print('Exact vertex root attributes:',len(rows),'roots=',len(set(r[1] for r in rows)),'zero-height=',sum(r[4]==0 for r in rows))
    if len(sys.argv)==3:
        p=Path(sys.argv[2]);assert not p.exists()
        with p.open('x',newline='',encoding='ascii') as f:
            w=csv.writer(f);w.writerow(('obj_vertex_zero_based','root_ordinal','root_local_x_m','root_local_y_m','height_from_root_m','root_ordinal_normalized'));w.writerows(rows)
        print('sha256',hashlib.sha256(p.read_bytes()).hexdigest())
