"""Root-anchored wind and source-pigment response for actual scan geometry (cm)."""
from math import sin,cos,hypot,sqrt
WIND=r"""
float speed=length(WindVelocity.xy);
if(speed<.001 || PlantHeight<1.)return 0.;
float h=saturate((LocalCm.z-RootZ)/PlantHeight);
if(h<.001)return 0.;
FDFMatrix frame=GetInstanceToWorldDF(Parameters);
float zScale=length(frame.M[2].xyz);
// Anchor phase to the physical root, not PerInstanceRandom or the actor
// origin. A foot-contact proxy keeps this exact root while leaning.
float2 center=RootX*frame.M[0].xy+RootY*frame.M[1].xy+RootZ*frame.M[2].xy+frame.M[3].xy+frame.PostTranslation.xy;
float seed=.5+.5*sin(dot(center*.01,float2(.31,.73)));
float2 dir=WindVelocity.xy/speed;float2 side=float2(-dir.y,dir.x);
float phase=Clock*(2.15+.85*seed)-dot(center*.01,dir)*.47+6.283185*seed;
float gust=.60+.40*sin(phase);
float flutter=sin(phase*2.8+LocalCm.x*.073+LocalCm.y*.047);
float s=speed/(5.+speed);
float gain=StemKind<1.5?.33:(StemKind<2.5?.26:.20);
float bent=min(36.,PlantHeight*zScale*gain*s*h*h);
float2 xy=bent*(dir*(.65+.35*gust)+side*(.34*sin(phase*.73)+.12*flutter*h));
float down=min(bent*.26,dot(xy,xy)/max(2.,2.*PlantHeight*zScale*h));
return float3(xy,-down);
"""
COLOR=r"""
float3 c=max(0.,Pigment);
float l=dot(c,float3(.2126,.7152,.0722));
float3 chroma=lerp(l.xxx,c,1.14);
float leaves=smoothstep(0.,.11,c.g-max(c.r*.95,c.b));
return saturate(chroma*lerp(1.,float3(.98,1.12,.95),leaves));
"""
# Numerical mirror for bounds/root and time-varying directional behavior.
def offset(z,root,height,wx,wy,t,kind,scale=1,center=(0,0),local=(0,0)):
    speed=hypot(wx,wy);h=max(0,min(1,(z-root)/max(1,height)))
    if speed<.001 or height<1 or h<.001:return (0,0,0)
    dx,dy=wx/speed,wy/speed
    seed=.5+.5*sin((center[0]*.31+center[1]*.73)*.01)
    phase=t*(2.15+.85*seed)-(center[0]*dx+center[1]*dy)*.0047+6.283185*seed
    gust=.60+.40*sin(phase);flutter=sin(phase*2.8+local[0]*.073+local[1]*.047)
    gain=.33 if kind<1.5 else .26 if kind<2.5 else .20
    bent=min(36,height*scale*gain*speed/(5+speed)*h*h)
    a=.65+.35*gust;b=.34*sin(phase*.73)+.12*flutter*h
    x=bent*(dx*a-dy*b);y=bent*(dy*a+dx*b);down=min(bent*.26,(x*x+y*y)/max(2,2*height*scale*h))
    return x,y,-down
