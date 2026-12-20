"""Compare an archived grid to logged support. Never infer contact from the grid."""
from pathlib import Path
import re
import sys
from RabbitSoles import Floor,seed,np


def compare(grid,path,archived=False):
    visit=path.read_text(errors='replace').split('VALLEY_GENESIS recipe=8 digest=845b1ddb')[1]
    assert 'Engine exit requested' in visit
    floor=Floor(grid)
    paths={(i,t):[float(v) for v in xyz.split(',')]+[float(arc)]
           for i,t,xyz,arc in re.findall(r'WILDS_PATH kind=5 id=(\d+) time=(\S+) xyz=(\S+) valid=1 effort=(\S+)',visit)}
    poses=re.findall(r'WILDS_BED id=(\d+) time=(\S+) xy_cm=(\S+) bed_cm=(\S+) lip_cm=(\S+) floor_cm=(\S+) known=(\d)',visit)
    assert paths and bool(poses)!=archived
    recorded={}
    for i,t,xy,bed,lip,soil,known in poses:
        assert known=='1' and (i,t) not in recorded
        x,y=map(float,xy.split(','))
        a,b,c=map(float,lip.split(','))
        assert np.isfinite([x,y,a,b,c,float(bed),float(soil)]).all()
        assert np.hypot(a-x,b-y)<24 and c>float(soil)
        recorded[i,t]=x,y,float(bed),c-float(soil)
    if not archived:
        assert set(paths)<=recorded.keys()
    for who in ('2670579147','712813770'):
        size=.94+.12*seed(int(who))
        samples=[]
        for (i,t),(x,y,z,effort) in paths.items():
            if i!=who:
                continue
            centre=z-11.82*size-.12-13.*effort
            if archived:
                samples.append([x,y,centre])
            else:
                u,v,w,_=recorded[i,t]
                # Position is printed to .01 cm and effort to .001.
                assert abs(u-x)<.0051 and abs(v-y)<.0051 and abs(w-centre)<.0116
                samples.append([u,v,w])
        assert samples
        p=np.asarray(samples)
        delta=10.*np.abs(p[:,2]-floor.at(p[:,:2]))
        print(who,'samples',len(p),'peak grid difference mm',round(delta.max(),5),
              'over .25 mm',sum(delta>.25))
    if recorded:
        print('minimum lower lip landmark above live floor mm',min(r[3] for r in recorded.values())*10.)


if __name__=='__main__':
    compare(Path(sys.argv[1]),Path(sys.argv[2]),sys.argv[3:]==['--archived'])
