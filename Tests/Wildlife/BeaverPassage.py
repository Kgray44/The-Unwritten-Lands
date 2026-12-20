"""Check all wet samples across one measured swimming lane, in SI units."""
from math import dist,isfinite,hypot,sqrt
from pathlib import Path
import sys


def verify(text,*,sampled=False):
    rows={}
    course=None
    origin=summary=None
    for line in text.splitlines():
        if not any(tag in line for tag in ('WILDS_REACH_LINE ','WILDS_REACH_CHECK ','WILDS_SHOAL ')):
            continue
        role,fields=line.split('WILDS_',1)[1].split(' ',1)
        data=dict(v.split('=') for v in fields.split())
        if role=='SHOAL':
            if data['clear']=='1' and origin is None:
                origin=data
            continue
        if course is None:
            course=data['course']
        assert course==data['course'] and summary is None
        if role=='REACH_CHECK':
            summary=data
            continue
        key=int(data['row']),int(data['col'])
        assert key not in rows and -8<=key[0]<=8 and -2<=key[1]<=2
        point=tuple(float(x)*.01 for x in data['xyz_cm'].split(','))
        current=tuple(map(float,data['current_mps'].split(',')))
        water,bed=float(data['surface_m']),float(data['bed_m'])
        assert len(point)==3 and len(current)==2 and water>bed
        assert all(map(isfinite,(*point,*current,water,bed)))
        rows[key]=point,current,water,bed
    assert origin and summary and origin['course']==course and int(summary['wet'])==len(rows)==85
    centre=rows[0,0][0]
    assert dist(centre[:2],tuple(.01*float(v) for v in origin['xy_cm'].split(',')))<.0001
    def axis(i,j,length):
        v=tuple((b-a)/length for a,b in zip(rows[-i,-j][0],rows[i,j][0]))
        assert abs(hypot(*v)-1.)<.000005
        return v
    front=axis(8,0,3.48)
    side=axis(0,2,.70)
    assert abs(sum(a*b for a,b in zip(front,side)))<.000005
    nz=front[0]*side[1]-front[1]*side[0]
    along=tuple(x/hypot(*front[:2]) for x in front[:2])
    grade,cross=float(origin['grade']),float(origin['cross'])
    assert abs(nz-1./sqrt(1.+grade*grade+cross*cross))<.000005
    assert abs(front[2]-grade*hypot(*front[:2]))<.000005
    assert abs(side[2]-grade*(along[0]*side[0]+along[1]*side[1])-
               cross*(along[0]*side[1]-along[1]*side[0]))<.000005
    deep,err,power,lateral=[],[],[],[]
    for (i,j),(p,current,water,bed) in rows.items():
        expected=tuple(x+i*.2175*y+j*.175*z for x,y,z in zip(centre,front,side))
        assert dist(p,expected)<.000005
        deep.append((p[2]-bed)*nz)
        err.append(abs(p[2]-water)*nz)
        x,y=[f/.96-c for f,c in zip(front,current)]
        power.append(x*along[0]+y*along[1])
        lateral.append(abs(y*along[0]-x*along[1]))
    assert abs(float(summary['bed_m'])-min(deep))<.000005
    assert abs(float(summary['residual_m'])-max(err))<.000005
    assert dist(tuple(map(float,summary['drive_mps'].split(','))),(min(power),max(power)))<.000005
    assert abs(float(summary['cross_mps'])-max(lateral))<.000005
    assert summary['room']=='1' and min(deep)>=.37 and max(err)<=.015
    if sampled:
        return rows,front,side
    return course,min(deep),max(err),min(power),max(power),max(lateral)


def test():
    rows=[f'WILDS_REACH_LINE course=4 row={i} col={j} xyz_cm={21.75*i},{17.5*j},100 '
          'surface_m=1 bed_m=.61 current_mps=.4,-.15'
          for i in range(-8,9) for j in range(-2,3)]
    rows+=['WILDS_REACH_CHECK course=4 wet=85 bed_m=.39 residual_m=0 drive_mps=.641667,.641667 cross_mps=.15 room=1',
           'WILDS_SHOAL course=4 xy_cm=0,0 grade=0 cross=0 clear=1']
    source='\n'.join(rows)
    assert verify(source)[0]=='4'
    blocked=''.join(f'WILDS_SHOAL course={k+9} xy_cm=1,1 grade=0 cross=0 clear=0\n' for k in range(12))
    assert verify(blocked+source)==verify(source)
    for before,after in [('row=-8','row=-7'),('col=1','col=2'),('grade=0','grade=.01'),
                         ('xyz_cm=0.0','xyz_cm=.5'),('course=4','course=5'),('clear=1','clear=0'),
                         ('wet=85','wet=84'),('room=1','room=0'),('bed_m=.61','bed_m=.72'),
                         ('surface_m=1','surface_m=1.02'),('.4,-.15','.41,-.15'),('.4,-.15','.4,.45')]:
        assert before in source
        try:
            verify(source.replace(before,after,1))
        except AssertionError:
            continue
        raise AssertionError(before)
    print('85 controlled samples and 12 damaged passages checked')


if __name__=='__main__':
    test()
    for path in sys.argv[1:]:
        text=Path(path).read_text(errors='replace')
        assert 'Engine exit requested' in text and '-BeaverPassage' in text and 'Fatal error' not in text
        print('course, minimum depth, peak deviation, relative drive range, peak cross drift',verify(text))
