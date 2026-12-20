"""Original brush rabbit section model. Reuses the private loft and GLB writer.

X forward, Z up, cm. Four stationary support actions for a V10 clearance
study. No graphics imports, level, animal or filesystem writes.
"""
from pathlib import Path
from math import sin, cos, pi
import runpy

lib=runpy.run_path(str(Path(__file__).with_name('PineStage.py')))
art=lib['art']
FUR,PALE,BLACK,ASH,EAR,FOOT=0x795946,0xD1BEA4,0x261E1D,0x5C514B,0xAA7366,0x98725A


def build():
    m=art['Body']()
    for name,parent,p in (
        ('root',None,(0.,0.,0.)),('pelvis','root',(-6.3,0.,10.)),
        ('tail','pelvis',(-13.9,0.,10.6)),('spine','pelvis',(-1.7,0.,11.7)),
        ('chest','spine',(4.1,0.,11.9)),('neck','chest',(6.6,0.,13.1)),
        ('head','neck',(10.3,0.,16.3)),('nose','head',(16.8,0.,15.25)),
        ('jaw','head',(12.1,0.,13.9))):
        m.joint(name,parent,p)
    rows=[
        (-15.4,10.,1.75,2.31,'pelvis'),(-14.2,10.1,4.62,5.45,'pelvis'),
        (-12.1,10.7,6.24,7.07,'pelvis'),(-9.7,11.2,6.93,7.62,'pelvis'),
        (-6.6,11.55,7.08,7.86,'pelvis'),(-3.9,11.6,6.85,7.67,{'pelvis':.47,'spine':.53}),
        (-1.3,11.38,6.56,7.52,'spine'),(1.,11.05,6.12,7.13,{'spine':.54,'chest':.46}),
        (3.4,11.,5.82,6.42,'chest'),(5.3,11.6,5.54,5.99,'chest'),
        (6.9,12.55,4.93,5.42,{'chest':.6,'neck':.4}),
        (8.35,14.12,4.41,4.85,'neck'),(9.58,15.82,4.59,4.78,'neck'),
        (11.23,16.68,4.87,4.9,'head'),(12.66,16.61,4.71,4.52,'head'),
        (14.,16.1,4.09,3.66,'head'),(15.07,15.54,3.18,2.65,'head'),
        (16.28,15.19,2.12,1.84,{'head':.58,'nose':.42}),
        (17.,15.31,1.22,1.02,'nose'),(17.48,15.33,.66,.45,'nose')]
    def shade(i):
        def color(c,s):
            if i==19: return BLACK
            if s<-.51: return PALE
            if s>.52: return ASH if i%3 else 0x685449
            return FOOT if s<-.27 or i>=16 else FUR
        return color
    m.loft('coat',[((x,0.,z),w,h,b,shade(i)) for i,(x,z,w,h,b) in enumerate(rows)],24)
    m.loft('tail', [((x,0.,z),w,h,'tail',lambda c,s:FUR if s>.03 else PALE)
                    for x,z,w,h in [(-17.35,11.97,.56,.54),(-16.8,11.57,1.59,1.52),
                                    (-15.74,11.,2.25,2.34),(-13.51,10.53,1.97,1.78)]])
    m.loft('jaw',[((x,0.,z),w,h,'jaw',PALE) for x,z,w,h in
                  [(12.51,13.41,2.97,1.12),(14.44,13.35,2.59,1.06),(16.38,14.03,1.26,.58)]])
    for side,s in (('left',-1),('right',1)):
        ear='ear_'+side
        m.joint(ear,'head',(9.23,2.08*s,19.45))
        m.loft(ear,[((x,s*y,z),w,h,ear,lambda c,t: EAR if t<-.48 else ASH)
                for x,y,z,w,h in [(9.4,1.99,18.47,1.07,.86),(9.05,2.13,20.22,1.32,.89),
                (8.54,2.48,22.51,1.53,.77),(7.94,2.78,24.55,1.35,.58),
                (7.35,2.98,26.19,.79,.34),(7.07,3.04,26.79,.27,.18)]],16)
        m.loft('eye_'+side,[((x,s*y,17.46),w,h,'head',col) for x,y,w,h,col in
               [(12.3,3.99,1.57,1.43,PALE),(12.52,4.55,1.4,1.23,PALE),
                (12.61,4.77,1.17,1.02,BLACK),(12.73,5.07,.86,.81,0x2A201A),
                (12.81,5.20,.33,.31,BLACK)]],16,(1.,0.,0.))
        for i in range(4):
            m.loft('whisker_'+side+str(i),[
                ((15.6,s*1.73,14.69+.26*i),.057,.048,'head',ASH),
                ((16.03-.34*i,s*4.47,14.75+.48*i),.037,.032,'head',FOOT),
                ((16.32-.62*i,s*(7.23-.34*i),14.28+.91*i),.012,.012,'head',PALE)],5,(0.,0.,1.))
        for hind in (False,True):
            pad=('rear_' if hind else 'front_')+side
            parent='pelvis' if hind else 'chest'
            if hind:
                shoulder,knee,ankle=(-8.,4.7*s,9.86),(-4.81,5.57*s,6.53),(-11.67,5.25*s,2.26)
                foot=(-4.16,s*5.37,0.)
                r=3.89
            else:
                shoulder,knee,ankle=(4.57,3.77*s,10.97),(4.,4.11*s,6.04),(7.63,3.72*s,1.97)
                foot=(10.,3.79*s,0.)
                r=1.83
            top,mid,end='base_'+pad,'bend_'+pad,'heel_'+pad
            for role,above,xyz in ((top,parent,shoulder),(mid,top,knee),(end,mid,ankle),(pad,end,foot)):
                m.joint(role,above,xyz)
            shift=art['add']
            m.loft('haunch_'+pad,[(shift(shoulder,(-2.,0.,4.53 if hind else 2.)),.68*r,.82*r,top,ASH),
                    (shift(shoulder,(-1.12,0.,1.36)),.91*r,1.45*r,top,FUR),
                    (shoulder,r,1.46*r,top,FUR),(knee,.83*r,.85*r,{top:.52,mid:.48},FUR),
                    (art['mul'](shift(knee,ankle),.5),.59*r,.55*r,mid,FOOT),
                    (ankle,.49*r,.4*r,end,FOOT)],16)
            x,y,z=foot
            wide=1.68 if hind else 1.34
            m.loft('paw_'+pad,[(ankle,.87*wide,.87,end,FOOT),
                    (((ankle[0]+x)*.5,y,1.34),wide,1.13,end,FOOT),
                    ((x,y,1.01),wide,.99,pad,PALE),((x+1.,y,.89),wide*.9,.83,pad,FOOT),
                    ((x+1.94,y,.67),wide*.55,.54,pad,ASH)],12)
    return m


def smooth(t):
    return t*t*(3.-2.*t)


def posture(t,action):
    weight={'Listen':0.,'Duck':smooth(t),'LowHold':1.,'Rise':smooth(1.-t)}[action]
    def turn(theta):
        return (0.,0.,sin(theta*.5),cos(theta*.5))
    still=sin(2*pi*t)
    # Start with the ears, lower the neck, retain a little nose movement.
    ear=1.-(1.-weight)**2
    return {'neck':turn(-.48*weight),'head':turn(.06*weight),
            'ear_left':turn(1.36*ear+.048*still*(1.-weight)),
            'ear_right':turn(1.33*ear-.042*still*(1.-weight)),
            'nose':turn(.075*sin(6*pi*t)),'tail':turn(-.14*weight)}


ACTIONS=('Listen','Duck','LowHold','Rise')


def study(m):
    return lib['encode'](m,{name:lambda t,key=name:posture(t,key) for name in ACTIONS},
                         'BrushRabbit','BrushCoat','BrushBody')
