"""Small A63 arithmetic oracle, independent of C++ tessellation.
Read the optional BirchModel.cpp TSV to check aggregate tip path and
exact vertex and triangle predictions. Never used to generate a world.
"""
from math import tau,cos,sin,hypot
import sys
import numpy as np

MASK=(1<<64)-1
UP=np.array([0.,0.,1.])


def mix(x):
    x=((x^(x>>30))*0xbf58476d1ce4e5b9)&MASK
    x=((x^(x>>27))*0x94d049bb133111eb)&MASK
    return x^(x>>31)


def ray(a):return np.array([cos(a),sin(a),0.])
def clip(a):return min(1.,max(0.,a))
def unit(x):return x/np.linalg.norm(x)


def inside(base,p):
    start=max(266.,hypot(*base[:2]))
    top=max(1290.,base[2])
    bottom=min(340.,base[2])
    r=hypot(*p[:2])
    def limit(x,a,b):return b-(b-a)**2/(b-2*a+x)
    if r>start:p[:2]*=limit(r,start,354.)/r
    if p[2]>top:p[2]=limit(p[2],top,1360.)
    if p[2]<bottom:p[2]=-limit(-p[2],-bottom,-270.)
    assert hypot(*p[:2])<=354.001 and 269.99<=p[2]<=1360.01
    return p


def lineage(i):
    key=mix(((204<<32)|(0x51000000+314*640+297+i))^(63<<32)^302)
    def d(n,k=0):return (mix((key+0x9e3779b97f4a7c15*(1+n+65536*k))&MASK)>>40)/16777216.
    return d


def grow(i,sign):
    d=lineage(i)
    def s(n,k=0):return d(n,k)*2.-1.
    age,exposure,shade,sun=.72,.45,.35,.78
    lee=np.zeros(3)
    if i>=16:
        age=(i%5)*.25
        exposure=round((i%8)/7.,4)
        shade=(i%3)*.5
        sun=1.-shade
        lee=np.array([.8,.6,0.])
    gap=ray(0.)*(.92*sign)
    old=ray(tau*d(7))
    first,last=463.+51*d(8)+109*shade,1091+104*d(9)+58*.72+42*shade-66*exposure
    tree=np.zeros((8,5,3))
    live=np.ones(8,bool)
    bearing,length,light=np.zeros((3,8))
    direction=np.zeros((8,3))
    for j in range(8):
        h=(j+(.22*s(10+j) if 0<j<7 else 0.))/7.
        t=(first+(last-first)*h-435.)/(last-435.)
        bend=old*(2.1+t*(26+23*d(19)))+np.cross(UP,old)*(t*(14*sin(8*t+tau*d(20))+4*s(21+j)))
        tree[j,0]=[4.,-2.,first+(last-first)*h]+bend+lee*(30*exposure*t*t)
        a=100+j
        bearing[j]=tau*d(39)+2.39996323*j+.27*s(a,1)
        facing=ray(bearing[j])
        light[j]=clip(.53+.18*sun+.37*(gap@facing)+.078*j-.48*shade)
        live[j]=j>=5 or d(a,2)>=.035+.42*(1.-light[j])*shade+.12*exposure*age
        length[j]=(171+117*d(a,3))*(.67+.43*light[j])*(1.-.28*j/7.) if live[j] else 16.+27*d(a,3)
        direction[j]=unit(facing+UP*(.16+.13*j+.24*s(a,4)))
    sites=[]
    for j in range(64):
        h=(j//16+.14+.72*d(600+j))*.25
        facing=ray(tau*((j%16+.31*s(j+600,1))/16.+d(41)+.17*(j//16)))
        sky=clip(.65+.23*sun-.51*shade+.42*(gap@facing)+.22*h)
        r=(150.+176.*d(j+600,2))*(.58+.51*sky)*(1.-.29*h*h)
        sites.append([*(facing*r+gap*(72*(.45+h))+UP*(416.+905.*h+80.*shade)),.08+.92*sky])
    sites=np.array(sites)
    votes=np.zeros(8,int)
    for k in range(4):
        delta=sites[:,None,:3]-tree[None,:,k]
        dist=np.linalg.norm(delta,axis=2)
        dist[:,~live]=np.inf
        got=dist.argmin(1)
        minimum=dist.min(1)
        for j in range(8):
            facing=ray(bearing[j])
            if live[j]:
                owned=(got==j)&(minimum<275)&(minimum>=49)
                votes[j]+=owned.sum()
                force=(delta[owned,j]*sites[owned,3:4]/minimum[owned,None]).sum(0)
                bias=.31*ray(bearing[j]+.21*s(100+j,10+k))+.17*light[j]*gap+.11*exposure*lee
                drag=.12+.27*j/7.-.23*age*(1.-j/7.)*k/3.
                pull=.61*unit(force) if force@force>1.e-9 else 0.
                direction[j]=unit(.86*direction[j]+pull+bias+drag*UP)
                step=direction[j]
            else:step=unit(facing+UP*.22)
            tree[j,k+1]=inside(tree[j,k],tree[j,k]+step*length[j]*.25)
        sites=sites[minimum>=49.]
    stems=[]
    spurs=0
    for j in range(8):
        if not live[j]:continue
        vigour=clip(.61*light[j]+.39*min(1.,votes[j]/24.))
        for k in range(4):
            n=200+8*j+k
            side=ray(bearing[j]+(1 if k%2 else -1)*(1.25-.11*k+.22*s(n,1)))
            opening=clip(.37+.42*vigour+.28*(gap@side)+.067*k-.25*shade)
            long=k==3 or d(n,2)<.14+.79*opening
            spurs+=int(not long)
            reach=62.+56.*d(n,3) if long else 12.+16.*d(n,3)
            base=tree[j,k+1]
            line=[base]
            for step in range(1,5):
                t=step*.25
                z=t*(.19+.69*opening-.44*age-.13*k)+.19*sin(np.pi*t)-.22*t*t*age
                vec=t*side+.31*t*t*gap+z*UP+.26*t*ray(bearing[j])
                line.append(inside(base,base+reach*vec))
            stems.append(line)
    tips=np.array(stems)
    assert np.array_equal(tips[:,0],tree[live,1:].reshape(-1,3))
    assert np.linalg.norm(np.diff(tips,axis=1),axis=2).min()>.0001
    assert np.linalg.norm(np.diff(tree,axis=1),axis=2).min()>.0001
    assert np.all(np.diff(tree[:,0,2])>0)
    return tree,tips,(64-len(sites),int(sum(~live)),spurs,float(tree[live,-1,0].sum()))


def size(l,retired,spurs):
    # Exact integer topology counts. No material, driver or resident sizing.
    shaft=(20,10,7,4)[l]
    primary=(8,5,3,3)[l]
    lateral=(4,3,0,0)[l]
    root=(8,6,4,0)[l]
    v=20*(shaft+1)+8*5*(primary+1)+retired
    t=38*shaft+8*8*primary+retired*primary
    if root:
        v+=35*(root+1)
        t+=56*root
    buds=4*(8-retired)
    if lateral:
        v+=buds*5*(lateral+1)
        t+=buds*8*lateral
    sprays=(buds-spurs)*(4,4,2,1)[l]+spurs+2*buds*(l>=2)
    v+=sprays*(32,6,4,4)[l]
    t+=sprays*(29,4,2,2)[l]
    return v,t


def study(receipt=None):
    expected={}
    cases=[]
    signatures=set()
    for i in range(32):
        triplet=[grow(i,sign) for sign in (-1,0,1)]
        assert all(np.array_equal(t[0][:,0],triplet[0][0][:,0]) for t in triplet)
        cases.append([t[2] for t in triplet])
        signatures.add(np.rint(triplet[1][0]*10).tobytes())
        for sign,(_,_,stats) in zip((-1,0,1),triplet):
            for l in range(4):
                v,t=size(l,*stats[1:3])
                assert max(v,t)<=(24000,8000,3200,900)[l]
                expected[i,sign,l]=(v,3*t,*stats)
    a=np.array(cases)
    diff=a[:,2,3]-a[:,0,3]
    assert len(signatures)==32 and (diff>0).sum()>=24
    print("distinct mm paths",len(signatures),"positive",sum(diff>0),"tip shift sum cm",np.percentile(diff,[0,50,100]))
    print("sites reached, retired arms, spurs",np.percentile(a[:,:,:3].reshape(-1,3),[0,50,100],axis=0))
    for l in range(4):
        bounds=np.array([v[:2] for k,v in expected.items() if k[2]==l])
        print(l,"vertex,index",np.percentile(bounds,[0,50,100],axis=0).tolist())
    if receipt:
        with open(receipt) as file:
            next(file)
            for line in file:
                if line.startswith("#"):
                    assert "errors=0 " in line
                    break
                i,s,_,_,l,*tail=line.split()
                v=expected.pop((int(i),int(s),int(l)))
                assert np.allclose(v,list(map(float,tail)),atol=.006,rtol=0.)
            else:raise ValueError("Missing end receipt")
        assert not expected
        print("all 384 C++ rows verified")


def sheet(path):
    # Strictly a drawing of the arithmetic control. No claim to show
    # tessellated or shaded branches. View from -Y, X right and Z up.
    from PIL import Image,ImageDraw,ImageFont
    im=Image.new("RGB",(2700,1836),"#f7f6ef")
    ink=ImageDraw.Draw(im)
    def text(x,y,title,size=17):
        ink.text((2*x,2*y),title,font=ImageFont.truetype("segoeui.ttf",2*size),fill="#18382b")
    text(32,10,"PAPER BIRCH     /     Competition for light",25)
    text(725,18,"Numerical skeleton    ·    above 4.35 m    ·    no foliage or game lighting",16)
    for col,sign in enumerate((-1,0,1)):
        x=260+430*col
        text(x-104,60,("Opening on the left","Neutral light","Opening on the right")[col],19)
        for j,i in enumerate((0,5,11)):
            tree,tips,stats=grow(i,sign)
            _,_,_,mean=stats
            y=324+261*j
            def project(p):
                return (int(2*x+.484*p[0]),int(2*y-.484*(p[2]-435.)))
            def line(points,c,w):
                ink.line([project(p) for p in points],fill=c,width=w,joint="curve")
            if not col:text(26,y-129,f"{i+1:02d}",21)
            ink.line((2*x-366,2*y,2*x+366,2*y),fill="#d6d8ce",width=2)
            heading=np.array([4.,-2.,435.])+2.1*ray(tau*lineage(i)(7))
            line([heading,*tree[:,0]],"#443527",7)
            for arm in tree:
                live=np.any(np.linalg.norm(tips[:,0]-arm[4],axis=1)<.0001)
                line(arm,"#665343" if live else "#b44a25",5)
            for axis in tips:
                span=np.linalg.norm(axis[4]-axis[0])
                line(axis,"#24705a" if span>=40 else "#9a8724",3)
            text(x-120,y+3,"Mean live tip X    "+format(mean/(8-stats[1])/100,"+.2f")+" m",14)
    text(33,881,"Brown   parent axes        Green   extensions of 40 cm or more        Ochre   shorter growth        Rust   dead stub",15)
    im.resize((1350,918),Image.Resampling.LANCZOS).save(path)


if __name__=="__main__":
    if len(sys.argv)>1 and sys.argv[1]=="--draw":sheet(sys.argv[2])
    else:study(sys.argv[1] if len(sys.argv)>1 else None)
