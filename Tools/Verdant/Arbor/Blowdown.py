"""A33. Root chambers and decaying trunks. Rigid, local cm, +X inward.

These meshes require signed support and physical approval from Core.
Use Response=0 and no WPO. No occupancy, ground edit or placement here.
"""
from dataclasses import dataclass
from math import pi,tau,sin,cos,hypot,asin
from random import Random

from Litter import Mesh, add, mix, mul, stem, ROOT, PADDING

BARK=(.071,.041,.022)
ROT=(.119,.057,.021)
MOSS=(.048,.073,.021)
HEART=(.033,.016,.008)
FIBRE=(.248,.135,.054)
WET=(.042,.036,.024)


@dataclass(frozen=True)
class Form:
    code:int
    species:str
    parent:str
    sizes:tuple=(1.,.47,.18,.064)


FORMS={"Overturn":Form(451,"RedSpruceC","Gale"),
       "Hollow":Form(452,"SugarMaple","Vault"),
       "Den":Form(453,"RedSpruceC","Break",(1.,.31,.128,.045)),
       "Undercut":Form(454,"RedSpruceC","Break",(1.,.31,.128,.045))}


def wood(a,t):
    furrow=cos(11.*a+2.2*sin(4.*t))+sin(21.*a-t)+.6*sin(33.*a+.8*t)
    damp=.55+.47*cos(4.*a+3.1*t)+.13*sin(41.*t+1.8*a)
    base=mix(BARK,ROT,.33+.22*sin(3.*a+1.34*t))
    c=mix(base,MOSS,max(0.,min(1.,damp+.47*sin(a)-.61)))
    return mul(c,.99+.16*furrow)


def endgrain(m,rim,forward,lod,hollow):
    # Rolls of exposed sapwood, broken annual rings and, in the maple,
    # a genuine recessed chamber. Keep a free 13 cm bore to 58 cm.
    n=len(rim)
    x=600. if forward else 0.
    z=20. if forward else 23.
    prev=None
    rings=[(1.,0.,BARK),(.92,.18,FIBRE),(.83,.44,ROT)]
    if hollow:
        rings.extend([(.76,1.,HEART),(.70,12.,ROT),(.68,41.,HEART),(.65,61.,HEART),(.52,65.,HEART)])
    else:
        count=(15,9,4,2)[lod]
        for k in range(1,count+1):
            rings.append((.83*(1.-k/(count+1)),.44+.12*k,mix(ROT,FIBRE,.44+.31*sin(k*2.14))))
    for i,(r,d,c) in enumerate(rings):
        row=[]
        for j,p in enumerate(rim):
            a=tau*j/n
            rel=(p[1],p[2]-z)
            k=r if i<3 or not hollow else 24.*r/hypot(*rel)
            offset=d+(.61*sin(a*4.)-.3*sin(11.*a))*r*(1.-r)
            q=(x+r*(1.-r)*(p[0]-x)*.12+(1. if not forward else -1.)*offset,
               k*rel[0],z+k*rel[1])
            row.append(m.v(p if i==0 else q,mul(c,.86+.15*sin(3.*a+1.62*i)),
                           .5+.47*r*cos(a),.5+.47*r*sin(a),2))
        if prev:
            for j in range(n):
                face=prev[j-1],prev[j],row[j],row[j-1]
                m.quad(*(face if forward else face[::-1]))
        prev=row
    center=m.v((x+(-1. if forward else 1.)*(68. if hollow else rings[-1][1]+.1),0.,z),
               HEART if hollow else FIBRE,.5,.5,2)
    for i in range(n):
        m.faces.append((center,row[i],row[i-1]) if forward else (center,row[i-1],row[i]))


def bole(m,lod,hollow):
    n=(56,32,16,12)[lod]
    count=(40,20,10,5)[lod]
    stations=[0.,24.]+[50.+500.*i/count for i in range(count+1)]+[576.,600.]
    previous=None
    for i,x in enumerate(stations):
        line=[]
        t=x/600.
        r=26.2-7.3*t+.76*sin(t*9.)
        up=max(0.,(abs(x-300.)-250.)/50.)**1.42
        cut=asin(3.5/r)
        for j in range(n+1):
            # The flattened narrow keel is part of the trunk itself.
            # Its outer two vertices are the same on every tier.
            s=(j%n)/(n-1)
            a=-.5*pi+cut+s*(tau-2.*cut)
            g=sin(pi*s)**.82
            wave=cos(7.*a+.6*sin(7.*t))+.63*sin(13.*a+t)+.31*cos(29.*a-4.*t)
            d=r+g*(.77*wave+.51*sin(5.*a-18.*t))
            y=d*cos(a)+g*1.1*sin(8.*t)
            z=r-3.+3.*up+d*sin(a)
            if not j%n or j%n==n-1:
                y=3.5 if not j%n else -3.5
                z=-3.+3.*up
            else:z=max(-2.68+3.*up,z)
            breakage=(5.3*sin(4.*a)+3.8*cos(11.*a)+1.4*sin(23.*a))*up*g
            line.append(m.v((x+breakage,y,z),wood(a,t*5.),j/n,x*.01,0))
        if previous:
            for j in range(n):m.quad(previous[j],previous[j+1],line[j+1],line[j])
        if x in (0.,600.):endgrain(m,[m.points[k] for k in line[:-1]],x>0,lod,hollow and x==0.)
        previous=line

    # Torn lateral branch collars, old pegs, a few forks and uneven
    # shelves of decay. Root every side branch inside the bole.
    for k in range(12):
        roll=Random((1973 if hollow else 2579)+k).uniform
        x=roll(8.,31.)+45.*k+35.+(38. if hollow and k==0 else 0.)
        a=roll(.17,pi-.17)
        h=26.-.012*x
        length=roll(9.,27.)+(11. if k==7 else 0.)
        path=[(x+s*length*.48,cos(a)*(h+s*length),h-3.+sin(a)*(h+s*length))
              for s in (-.44,0.,.42,1.)]
        stem(m,path,[5.9,5.5,3.1,1.37],(8,6,4,3)[lod],wood(a,x*.01),k,snap=1.81)
        if lod<2 and k%2:
            p=mix(path[1],path[2],.69)
            stem(m,[p,add(p,(5.,-4.,9.)),add(p,(11.,-3.,12.))],
                 [1.72,1.11,.69],(6,4)[lod],ROT,k,snap=.73)
    if lod>1:return
    for i in range(27 if lod==0 else 11):
        # Small bracket fungi follow a damp flank of the bark.
        x=109.+339.*((i*.618034)%1.)
        h=26.2-.0122*x+.76*sin(.015*x)
        a=.3+.41*sin(i*4.7)
        side=-1. if i%5 else 1.
        q=(x,side*(h-5.)*cos(a),h-3.+h*sin(a))
        stem(m,[q,add(q,(0.,side*5.4,1.5)),add(q,(1.,side*9.3,1.1))],
             [1.57,3.14,1.1],(8,5)[lod],(.155,.076,.029),i,snap=.51,tag=2)


def arch(m,lip,lod):
    def path(nodes):return [add(lip,p) for p in nodes]
    n=(12,8,6,5)[lod]
    # Both outer feet anchor on the lip plane. At the interior edge
    # several interlocked, offset ribs curve over the same clear space.
    for j,x in enumerate((6.,79.)):
        rib=path([(x,-39.,-8.),(x,-39.,17.),(x-3.,-39.,51.),
                  (x-1.,-31.,64.),(x+4.,-8.,68.+4.*j),(x+1.,24.,66.),
                  (x-3.,39.,53.),(x,39.,19.),(x,39.,-8.)])
        stem(m,rib,[5.6,8.,8.1,7.,8.4,7.3,8.,8.,5.8],n,wood(j,1.),j,tag=0)
    # Three spreading roots from the rear pad divide over the chamber.
    # Their offsets and cambial widths separate unequal forks at the lip.
    for j,(y,elbow,base,w) in enumerate(((-34.,-30.,-24.,.72),(-26.,-14.,-24.,1.08),
            (-11.,-7.,-3.,.69),(2.,-2.,-3.,1.12),(12.,14.,-3.,.81),
            (21.,16.,26.,.95),(33.,31.,26.,.67))):
        z=69.-.18*abs(y)
        pts=path([(6.+3.*cos(j),y,z),(27.+8.*sin(j),elbow,z+2.*cos(j)),
                  (61.+7.*cos(j),.58*elbow+.42*base,z+4.+1.5*sin(j)),
                  (81.,base,z),(96.,base,z-3.),(109.,base*.40,34.),(113.,base*.24,-7.)])
        stem(m,pts,[3.8*w,5.6*w,6.9*w,7.9*w,8.*w,8.3*w,4.1*w],n,
             wood(j*.91,.3),31+j,tag=0)
    for sign in (-1,1):
        for k,(start,middle,end) in enumerate(((9.,21.,11.),(14.,31.,39.),
                                                (45.,37.,26.),(50.,60.,48.))):
            nodes=path([(5.,39.*sign,start),(31.,(41.+4.*sin(2.*k))*sign,middle+5.*sign),
                        (61.,(42.+3.*cos(k))*sign,end+8.*cos(1.7*k)),(80.,38.*sign,end)])
            widths=[8.,6.4,5.,2.4] if k%2 else [3.6,5.2,6.7,8.2]
            stem(m,nodes,widths,n,wood(1.4*k,sign),19+k,tag=0)
        if lod<3:
            # Two twisting lateral roots fork low and sweep back over the roof.
            for k in range(2):
                x=6.+73.*k
                v=1.-2.*k
                pts=path([(x,sign*39.,7.),(x+v*10.,sign*47.,22.),
                          (x+v*32.,sign*46.,39.+5.*k),(x+v*49.,sign*42.,58.),
                          (x+v*54.,sign*26.,70.),(x+v*65.,sign*4.,71.)])
                stem(m,pts,[7.1,5.4,4.3,3.4,2.9,1.2],n,wood(k+.81,.4),k,tag=0)
                if not lod:
                    p=pts[2]
                    stem(m,[p,add(p,(16.*v,4.*sign,-8.)),add(p,(36.*v,-3.*sign,-14.))],
                         [3.21,2.4,1.05],7,ROT,20+k,snap=.8)
        if lod<2:
            for k in range(5):
                y=sign*(28.+k)
                pts=path([(7.,y,65.),(4.-k,sign*(35.+k),56.),
                          (-1.-2.*k,sign*(38.+k),28.+13.*sin(3.78*k+sign))])
                stem(m,pts,[2.4,1.61,.46],(6,4)[lod],ROT,k,snap=.22)


def plate(m,lod):
    # A fan of lifted radial roots behind the torn butt. Two low roots
    # penetrate actual bearing pads. The others end in fresh breaks.
    n=(12,8,6,5)[lod]
    stem(m,[(10.,0.,-7.),(9.,0.,19.),(5.,-15.,58.),(-4.,-8.,89.)],
         [13.,17.,18.,9.],n,ROT,54,snap=4.,tag=0)
    stem(m,[(3.,1.,27.),(7.,-32.,35.),(8.,-56.,22.),(8.,-56.,-7.)],
         [14.,13.,10.,7.],n,BARK,31,tag=0)
    for j in range(12):
        a=.34+j*2.62/11.
        r=Random(839+j).uniform
        reach=r(74.,103.)
        def spur(t):
            return (4.-36.*t*t+r(-3.,3.),-9.+reach*t*cos(a),27.+reach*t*sin(a))
        line=[spur(t) for t in (.02,.28,.52,.74,1.)]
        stem(m,line,[11.,9.,6.7,4.,1.57],n,wood(a,1.),j,snap=1.24,tag=0)
        for k in range((4,3,1,0)[lod]):
            p=mix(line[k],line[k+1],.71)
            v=(r(-14.,-5.),r(-10.,6.),r(9.,23.))
            q=add(p,v)
            stem(m,[p,q,add(q,(-7.,1.,3.))],[2.66,1.49,.38],(6,4,3)[lod],ROT,j+k,snap=.5)
    stem(m,[(5.,5.,33.),(-5.,34.,52.),(-18.,54.,61.),(-20.,66.,63.)],
         [14.,13.,10.,7.],n,wood(1.,1.),37,tag=0)


def model(name,lod):
    m=Mesh()
    code=FORMS[name].code
    if code<453:bole(m,lod,code==452)
    if code==451:
        plate(m,lod)
        arch(m,(-26.,99.,0.),lod)
    if code>=453:
        arch(m,(0.,0.,0.),lod)
    if code==453:
        stem(m,[(150.,0.,-8.),(150.,0.,22.),(146.,1.,66.),(148.,3.,99.)],
             [18.,19.,14.,12.],(28,16,10,7)[lod],BARK,33,snap=18.,tag=0)
        stem(m,[(117.,0.,-7.),(113.,0.,24.),(110.,0.,46.),(135.,0.,65.),(145.,0.,65.)],
             [9.,12.,13.,15.,13.],(16,10,7,5)[lod],wood(.2,.8),91,tag=0)
    m.finish()
    m.uv=m.uv1
    del m.uv1
    return m
