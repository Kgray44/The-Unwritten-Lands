"""High crowns on established upright spruce and sugar maple, centimetres.
Run in UE with -ArborHighwood. All originals and lower growth remain in place.
"""
from math import sin, cos, pi
from pathlib import Path
from random import Random
import sys
sys.path.insert(0, str(Path(__file__).resolve().parent))
import Spruce as S
import Maple as M
from Spruce import at, mix, along, mul, tube, PADDING

SIZES = [1., .48, .205, .081]
MATERIALS = {"Spire": "MI_RedSpruceC_Spire", "Vault": "MI_SugarMaple_Vault"}


def model(name, lod):
    pine = name == 'Spire'
    assert name in MATERIALS and 0 <= lod < 4
    m = S.Mesh()
    bark = S.BARK if pine else M.BARK
    colour = S.SPRUCE if pine else M.LEAF
    # Root of the new leader is embedded inside the stock bole below
    # the 420 cm wind hinge. Do not move root flare, seats or lower limbs.
    whorls = 10 if pine else 9
    def joint(i):
        u = i/whorls
        return (4.+(14. if pine else 25.)*u*sin(5.*u), -2.+18.*u*sin(9.*u),
                (865. if pine else 798.) + u*(1370. if pine else 1310.))
    spine = [(4.,-2.,303.),(4.,-2.,396.),(4.,-2.,610.)]+[joint(i) for i in range(whorls+1)]
    widths = [6.8,12.7,11.9]+[10.8*(1.-(i/whorls)**1.55)+.84 for i in range(whorls+1)]
    tube(m,spine,widths,(14,9,6,4)[lod],bark,[0.]*len(spine),0,True)
    for i in range(whorls):
        u = i/whorls
        count = 5 if pine else 2
        for side in range(count):
            seed = 8461*i+127*side+(3405 if pine else 8892)
            r = Random(seed).uniform
            base = joint(i)
            az = i*(2.373 if pine else 1.61)+side*2*pi/count+r(-.28,.28)
            reach = (433.*(1.-.85*u**1.9) if pine else 506.*(.63+.41*sin((.08+u)*pi)))*r(.82,1.14)
            rise = (r(-84.,92.)+105.*u if pine else (2240.-base[2])*r(.32,.74))
            bend = r(-.32,.32)
            if (i==0 and side==0) or (pine and i in (2,4) and side==1):
                if lod<2:
                    tube(m,[base,at(base,az,reach*.24,-67.)],[4.1,1.8],5,S.SILVER,[0.,0.],cap=True)
                continue
            body = [at(base,az+bend*t,reach*t,rise*t-(63. if pine else 39.)*sin(t*pi))
                    for t in (0.,.26,.52,.77,1.)]
            width = (4.1 if pine else 6.4)*(1.-.63*u)
            if lod<2:
                tube(m,body,[width*k for k in (1.,.77,.59,.33,.08)],6 if lod==0 else 3,bark,[0.]*5)
            else:
                m.bough(body,width,bark,0.)
            pairs = 4 if pine else 6
            for j in range(pairs*2):
                k,hand = divmod(j,2)
                r = Random(786*seed+j).uniform
                sign = 1. if hand else -1.
                t = .22+.76*k/(pairs-1)
                p = along(body,t)
                length = (r(92.,172.)*(1.-.55*u) if pine else r(103.,205.))*(1.18-.54*t)
                theta = az+bend+sign*r(.59,1.47)
                q = at(p,theta,length,r(-52.,22.) if pine else r(-16.,102.))
                mid = at(mix(p,q,.55),theta+pi*.5,sign*15.,r(-26.,22.))
                twig = [p,mid,q]
                if lod==0:
                    tube(m,twig,[1.62,1.08,.24],3,S.TWIG,[0.]*3)
                else:
                    m.bough(twig,1.68,S.TWIG,0.)
                for n in range(6 if pine else 10):
                    r = Random(279*seed+19*j+n).uniform
                    if lod==3 and (n%3!=1 or j%2!=i%2):
                        continue
                    if lod==2 and n%2==0:
                        continue
                    start = along(twig,.08+.9*(n//2)/(2 if pine else 4))
                    angle = theta+(-1. if n%2 else 1.)*r(.36,1.38)
                    span = r(76.,129.) if pine else r(88.,139.)
                    size = r(22.,35.) if pine else r(25.,39.)
                    if lod>=2:
                        span *= (1.21 if lod==2 else 1.44)
                        size *= (1.74 if lod==2 else 2.04)
                    end = at(start,angle,span,r(-69.,21.) if pine else r(-47.,52.))
                    tint = mul(colour,r(.68,1.22)*(.87+.23*u))
                    roll = r(-.96,.96)
                    if pine:
                        S.fan(m,start,end,size,roll,tint,0.,.78,lod,far=lod>=2)
                    else:
                        M.spray(m,start,end,roll,size,tint,0.,.78,lod)
    return m


def author():
    import AuthorSpruce as a
    import unreal as ue
    a.require({'-arborhighwood','-unattended','-renderoffscreen'}<=a.command,'isolated editor only')
    a.SPECIES='Highwood'
    a.botanical=__import__('Highwood')
    pending=[]
    for form, material in MATERIALS.items():
        a.require(not a.E.does_asset_exist(a.ROOT+'/SM_Highwood_'+form),'would replace '+form)
        mat=a.E.load_asset(a.ROOT+'/'+material)
        a.require(mat,material)
        pending.append(a.mesh(form,mat))
    for tree in pending:
        a.boundary()
        a.save(tree)
    ue.log('HIGHWOOD saved=2')


if __name__=='__main__':
    author()
