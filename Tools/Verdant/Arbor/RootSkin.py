"""7901. Source-only patina on the outside of the 3303 Undercut.
Retain the rigid material and original face set. No body, grant or writer.
"""
from math import cos, exp, sin, tau
import ArchFit

REVISION = 7901
HOST = 'Undercut'
MATERIAL = 'MI_RedSpruceC_Break'
NAME = 'SM_Blowdown_UndercutBark'
COUNTS = (2888,1832,1224,820)
# A ring range on the first arch and the seven feeder roots, in 3303
# author order. The other arch, lower +Y rib and entire rear stay intact.
SPANS = ((0,9),) + tuple((18+7*i,7) for i in range(7))
SIG = (
    'ebff2f79655c8a651f422dc849d43488f61270ecb23a86d91ffe1aef647d3ca5',
    'a832a5fb6afa1bd7a7f804398ff729c41ee6e67f509230a9f3fec1d9852ae188',
    'f30429b05c0ef823586032889563156b6052e930c1b5ffbb8bd7e4f2d45d338d',
    '73bb2b47cfb0bf4a79cda93cb00e84e13c8580d2c988c6f2a2d0951464e7566c',
)


def blend(a,b,w):
    return tuple(x+(y-x)*w for x,y in zip(a,b,strict=True))


def saturate(x):
    return min(max(x,0.),1.)


def smooth(x):
    t=saturate(x)
    return t*t*(3.-2.*t)


def junctions(m,n):
    # True buried fork centres from the first and second ring of each
    # feeder. Average the complete ring without its periodic seam duplicate.
    def centre(r):
        pts=m.points[r*n:r*n+n-1]
        return tuple(sum(axis)/len(pts) for axis in zip(*pts))
    return [(centre(first),centre(first+1)) for first,_ in SPANS[1:]]


def stain(p,normal,branch,j,u,v,base,forks):
    x,y,z=p
    if branch:
        if j>2:return base,(u,v)
        weight=smooth((65.-x)/39.)*smooth((z-44.)/16.)
        # Every strand has its own weather history. A dark socket gives
        # way to exposed cambium at a fork, then undisturbed bark.
        w=branch-1
        q,r=forks[w]
        phase=.84+2.399963*w
        exposure=.38+.35*cos(phase+.3)
        socket=exp(-((x-q[0])/11.)**2)
        split=exp(-((x-r[0])/14.)**2)*(.5+.5*sin(phase+1.9))
    else:
        if j<2 or j>6:return base,(u,v)
        weight=smooth((z-31.)/18.)
        # Around the radial shoulders near y=-30,-8,+24 there are
        # actual unions with the feeders, rather than evenly tiled knots.
        w=min((0,2,5),key=lambda i:abs(y-forks[i][0][1]))
        q,r=forks[w]
        phase=1.34+.38*w
        exposure=.43+.25*sin(.16*y+1.7)
        socket=exp(-((y-q[1])/6.)**2-((z-q[2])/7.2)**2)
        split=exp(-((y-q[1])/11.)**2-((z-q[2]-5.)/5.2)**2)

    if weight<=0.:return base,(u,v)
    # Periodic shoulders. Tiled U may cross zero but stays on the solid
    # bark branch of NeedleTissue, strictly below the 1.5 threshold.
    a=tau*(0. if u==1. else u)
    meander=sin(.15*y+.064*z+.107*x+phase)
    ripple=sin(a*2.+.071*z-.038*x+phase)
    course=sin(a*3.+meander*.87+.61*j+phase)
    edge=sin(a+phase-.31*j)
    lip=.61*socket+.39*split
    across=.068*meander+.024*edge+.012*ripple+.026*lip*edge
    along=.012*ripple+.009*course+.011*lip*edge
    # Work in linear pigment. Pool cool humus and a little moss on wet
    # ledges. Splits follow real joints and expose isolated warm slivers.
    pocket=smooth((.56+normal[2])*.80)*smooth(.35+.49*meander+.26*course)
    raised=smooth(.33+.53*course+.22*edge)
    dry=smooth(.11+.72*raised+.44*exposure-.47*socket)
    c=blend((.035,.021,.015),(.144,.088,.052),dry)
    c=blend(c,(.043,.058,.020),.91*pocket)
    c=blend(c,(.186,.102,.041),split*smooth(.38+.61*ripple)*.81)
    crust=.66+.33*raised+.23*exposure-.35*socket
    target=tuple(value*crust for value in c)
    # No normal, flex, opacity or material-class edit.
    return blend(base[:3],target,weight)+(base[3],),(u+weight*across,v+weight*along)


def model(name,lod):
    if name!=HOST or type(lod) is not int or lod not in range(4):
        raise ValueError('7901 applies only to 454, levels 0 through 3')
    m=ArchFit.model(HOST,lod)  # validates the complete 3303 signature
    if len(m.faces)!=COUNTS[lod]:raise ValueError('changed root arch')
    n=(12,8,6,5)[lod]+1
    forks=junctions(m,n)
    for b,(first,count) in enumerate(SPANS):
        for j in range(count):
            for k in range(n):
                i=(first+j)*n+k
                u,v=m.uv[i]
                if (u,v)!=(k/(n-1),j/(count-1)) or m.colors[i][3]!=0.:
                    raise ValueError('changed 3303 order or rigid bark')
                col,uv=stain(m.points[i],m.normals[i],b,j,u,v,m.colors[i],forks)
                if not (uv[0]<1.5 and all(0.<=c<=1. for c in col)):
                    raise ValueError('invalid opaque tissue')
                m.uv[i],m.colors[i]=uv,col
    if ArchFit.fit.signature(m)!=SIG[lod]:
        raise ValueError('unrecognized surface revision')
    return m
