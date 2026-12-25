"""Source-only pixel-area filter study for exact V5 inland optical spectrum.
No new forcing, phase, amplitude, depth, transport, foam, or production default.
"""
import math
from pathlib import Path
from hashlib import sha256
from StudioInlandWaterLocalAirSpectrum import BASE_ANGLES,WAVELENGTHS,SLOPES,random4,dot,smooth,DERIVATIVE_PACKAGE as V5_PACKAGE
from StudioInlandWater import original_normalize
from StudioInlandWaterV2 import once
DERIVATIVE_PACKAGE='/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint'
V5_ASSET_SHA='ad4a15ac9f6e31df55cb15837180727527d72e7655a20dfb529d0dd56dbe0a10'
V5_CODE_SHA='d1e417b2e39992f5b4557e8c684bbab5f4b6727b4c17f9fe984cbc49a471d614'
OLD_FILTER='''        float studioFoot=max(abs(dot(ddx(p),studioDir)),abs(dot(ddy(p),studioDir)));
        float2 studioSide=float2(-studioDir.y,studioDir.x);
        float studioAcross=max(abs(dot(ddx(p),studioSide)),abs(dot(ddy(p),studioSide)));
        float studioResolved=1.-smoothstep(.16,.48,max(studioFoot/studioLam,studioAcross/studioSpacing));'''
NEW_FILTER='''        // Pixel-area mean of a locally affine directional phase: sinc on
        // each screen-space axis. Primary-lobe + conservative post-Nyquist
        // taper suppresses sign inversion and residual spatial alias risk.
        float2 studioCycles=abs(float2(dot(studioPixelDx,studioDir),dot(studioPixelDy,studioDir)))/studioLam;
        float2 studioArg=max(.0001,3.14159265359*min(1.,studioCycles));
        float2 studioCarrier=saturate(sin(studioArg)/studioArg)*(1.-smoothstep(.5,1.,studioCycles));
        // Packet envelope is locally held, not an exact integral of nonlinear
        // weights. A pixel spanning a substantial lattice cell transfers that
        // unresolved envelope detail to the same existing roughness energy.
        float2 studioEnvelopeSpan=(abs(studioPixelDx)+abs(studioPixelDy))/studioSpacing;
        float2 studioEnvelope=1.-smoothstep(.5,1.,studioEnvelopeSpan);
        float studioResolved=studioCarrier.x*studioCarrier.y*studioEnvelope.x*studioEnvelope.y;'''
def patch(v5_code):
    if sha256(v5_code.encode()).hexdigest()!=V5_CODE_SHA:raise ValueError('Exact native V5 HLSL differs')
    code=once(v5_code,'float studioU=length(studioOpticalWind);','float2 studioPixelDx=ddx(p);\nfloat2 studioPixelDy=ddy(p);\nfloat studioU=length(studioOpticalWind);')
    return once(code,OLD_FILTER,NEW_FILTER)
def extract_v5(path):
    b=Path(path).read_bytes()
    if sha256(b).hexdigest()!=V5_ASSET_SHA:raise ValueError('Exact actual V5 asset differs')
    marker=b'float2 p = PositionCm.xy*.01;'
    if b.count(marker)!=1:raise ValueError('Exact V5 surface code field differs')
    at=b.index(marker);c=original_normalize(b[b.rfind(b'\0',0,at)+1:b.index(b'\0',at)].decode())
    if sha256(c.encode()).hexdigest()!=V5_CODE_SHA:raise ValueError('Exact native V5 HLSL differs')
    return c
def sinc(x):return 1. if abs(x)<1.e-12 else math.sin(math.pi*x)/(math.pi*x)
def box_transfer(cycles_x,cycles_y):return sinc(cycles_x)*sinc(cycles_y)
def pixel_transfer(pixel_dx,pixel_dy,direction,wavelength,spacing):
    if not all(math.isfinite(q) for q in (*pixel_dx,*pixel_dy,*direction,wavelength,spacing)) or wavelength<=0 or spacing<=0:raise ValueError('Invalid affine footprint')
    cycles=tuple(abs(dot(d,direction))/wavelength for d in (pixel_dx,pixel_dy))
    carrier=tuple(max(0.,min(1.,sinc(min(1.,k))))*(1.-smooth((k-.5)/.5)) for k in cycles)
    spans=tuple((abs(pixel_dx[j])+abs(pixel_dy[j]))/spacing for j in range(2))
    env=tuple(1.-smooth((q-.5)/.5) for q in spans)
    return math.prod(carrier)*math.prod(env)


def legacy_pixel_transfer(pixel_dx,pixel_dy,direction,wavelength,spacing):
    # Exact prior HLSL directional max heuristic, for same-footprint A/B only.
    side=(-direction[1],direction[0]);foot=max(abs(dot(d,direction)) for d in (pixel_dx,pixel_dy));across=max(abs(dot(d,side)) for d in (pixel_dx,pixel_dy))
    return 1.-smooth((max(foot/wavelength,across/spacing)-.16)/(.48-.16))

def witness(wind,time,p=(0.,0.),fetch=None,pixel_dx=(.001,0.),pixel_dy=(0.,.001),legacy=False):
    u=math.hypot(*wind);axis=tuple(v/max(u,.001) for v in wind)
    response=smooth((u-.25)/(4.5-.25));base=sum(a*a for a in SLOPES)
    sx=sy=energy=var=resolved_var=height_bound=0.
    for i,(nom,nomamp,angle) in enumerate(zip(WAVELENGTHS,SLOPES,BASE_ANGLES)):
        nk=2*math.pi/nom;no=math.sqrt(9.80665*nk+.000072*nk**3);group=(9.80665+3*.000072*nk*nk)/(2*no)
        drift=(group*math.cos(angle),group*math.sin(angle));spacing=nom*(3.4+.35*(i%3))
        q=tuple((p[j]-drift[j]*time)/spacing for j in range(2));cell=tuple(math.floor(x) for x in q);f=tuple(q[j]-cell[j] for j in range(2))
        th=tuple(math.pi/2*v*v*(3-2*v) for v in f);h=tuple(math.cos(v) for v in th);jv=tuple(math.sin(v) for v in th);dt=tuple(3*math.pi*v*(1-v) for v in f)
        dh=tuple(-jv[j]*dt[j] for j in range(2));dj=tuple(h[j]*dt[j] for j in range(2))
        for corner,(a,b) in enumerate(((0,0),(1,0),(0,1),(1,1))):
            wx=(h[0],jv[0])[a];wy=(h[1],jv[1])[b];W=wx*wy
            grad=((dh[0],dj[0])[a]*wy/spacing,wx*(dh[1],dj[1])[b]/spacing)
            ra,rl,rp,rr=random4(cell[0]+a,cell[1]+b,i)
            theta=angle+(ra-.5)*1.40;d=(math.cos(theta),math.sin(theta));lam=nom*(.82+.36*rl)
            k=2*math.pi/lam;omega=math.sqrt(9.80665*k+.000072*k**3)
            directional=math.sqrt(.06+.94*max(0.,dot(d,axis))**.65)
            amp=nomamp*math.sqrt(.6+.8*rr)*directional;energy+=amp*amp*W*W
            if fetch is not None:amp*=math.sqrt(max(0.,1.-math.exp(-max(0.,fetch)/(4.*lam))))
            phase=k*dot(((f[0]-a)*spacing,(f[1]-b)*spacing),d)-math.fmod((omega-k*dot(drift,d))*time,2*math.pi)+2*math.pi*rp
            ac=tuple(v*W for v in d);ass=tuple(v/k for v in grad)
            som=(legacy_pixel_transfer if legacy else pixel_transfer)(pixel_dx,pixel_dy,d,lam,spacing)
            sx+=amp*som*(ac[0]*math.cos(phase)+ass[0]*math.sin(phase));sy+=amp*som*(ac[1]*math.cos(phase)+ass[1]*math.sin(phase))
            local=.5*amp*amp*(dot(ac,ac)+dot(ass,ass));var+=local*(1.-som*som);resolved_var+=local*som*som;height_bound+=amp*abs(W)/k
    n=response*min(2.5,math.sqrt(base/max(.000001,energy)))
    return dict(slope=(sx*n,sy*n),unresolved_variance=var*n*n,resolved_variance=resolved_var*n*n,amplitude_bound_m=height_bound*n,transport=0.,foam=0.,wave_solved=False)
