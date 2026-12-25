"""Bounded directional short-wave optical spectrum; never physical water.
Uses existing coherent Living Air texture pair with measured upwind fetch in B.
"""
import math
from hashlib import sha256
from StudioInlandWaterLocalAir import patch as prior_patch, REQUIRED_CUSTOM_INPUTS
from StudioInlandWaterV3 import WAVELENGTHS,SLOPES,arr
from StudioInlandWaterV2 import once
DERIVATIVE_PACKAGE='/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterLocalAirSpectrum'
PRIOR_SHA='5522197c37ee1f788210f70b8a268f19b2111a9df0080eee98b6d00d3da19a63'
# World-fixed azimuth strata; detuning/rotation per packet is fixed by hashed
# world cell, not local wind or frame. Wave energy responds to actual wind.
BASE_ANGLES=tuple(2*math.pi*((i*5)%12+.5)/12 for i in range(12))
SPECTRUM=r"""
float studioU=length(studioOpticalWind);
float studioResponse=smoothstep(.25,4.5,studioU);
float2 studioLocalAxis=studioOpticalWind/max(studioU,.001);
float studioUnresolvedVariance=0.;
float2 studioSpectrumSlope=0.;
float studioEnergy=0.,studioBaseEnergy=0.;
float studioLams[12]=@WL@;
float studioAmps[12]=@SL@;
float studioBaseAngles[12]=@AN@;
// Independent compact packet carriers rather than one global striped carrier
// per band. Local accepted wind controls energy, never phase coordinates.
[unroll] for(int studioWave=0;studioWave<12;++studioWave)
{
    float studioNomLam=studioLams[studioWave];
    float studioNomK=6.28318530718/studioNomLam;
    float studioNomOmega=sqrt(9.80665*studioNomK+.000072*studioNomK*studioNomK*studioNomK);
    float studioGroup=(9.80665+3.*.000072*studioNomK*studioNomK)/(2.*studioNomOmega);
    float studioBaseAngle=studioBaseAngles[studioWave];
    float2 studioGroupDir=float2(cos(studioBaseAngle),sin(studioBaseAngle));
    float2 studioDrift=studioGroup*studioGroupDir;
    float studioSpacing=studioNomLam*(3.4+.35*float(studioWave%3));
    float2 studioLattice=(p-studioDrift*t)/studioSpacing;
    float2 studioCell=floor(studioLattice),studioF=frac(studioLattice);
    float2 studioTheta=1.57079632679*studioF*studioF*(3.-2.*studioF);
    float2 studioH=cos(studioTheta),studioJ=sin(studioTheta);
    float2 studioDT=9.42477796077*studioF*(1.-studioF);
    float2 studioDH=-studioJ*studioDT,studioDJ=studioH*studioDT;
    float4 studioWeights=float4(studioH.x*studioH.y,studioJ.x*studioH.y,studioH.x*studioJ.y,studioJ.x*studioJ.y);
    float4 studioDX=float4(studioDH.x*studioH.y,studioDJ.x*studioH.y,studioDH.x*studioJ.y,studioDJ.x*studioJ.y)/studioSpacing;
    float4 studioDY=float4(studioH.x*studioDH.y,studioJ.x*studioDH.y,studioH.x*studioDJ.y,studioJ.x*studioDJ.y)/studioSpacing;
    float2 studioOffsets[4]={float2(0.,0.),float2(1.,0.),float2(0.,1.),float2(1.,1.)};
    float studioNomAmp=studioAmps[studioWave];
    studioBaseEnergy+=studioNomAmp*studioNomAmp;
    [unroll] for(int studioCorner=0;studioCorner<4;++studioCorner)
    {
        int2 studioID=int2(studioCell+studioOffsets[studioCorner]);
        uint studioHash=(uint(studioID.x)*0x8da6b343u)^(uint(studioID.y)*0xd8163841u)^(uint(studioWave+1)*0xcb1ab31fu);
        studioHash^=studioHash>>16;studioHash*=0x7feb352du;studioHash^=studioHash>>15;studioHash*=0x846ca68bu;studioHash^=studioHash>>16;
        float studioRandAngle=float(studioHash>>8)*(1./16777216.);
        studioHash^=0x9e3779b9u;studioHash^=studioHash>>16;studioHash*=0x7feb352du;studioHash^=studioHash>>15;studioHash*=0x846ca68bu;studioHash^=studioHash>>16;
        float studioRandLam=float(studioHash>>8)*(1./16777216.);
        studioHash^=0xa511e9b3u;studioHash^=studioHash>>16;studioHash*=0x7feb352du;studioHash^=studioHash>>15;studioHash*=0x846ca68bu;studioHash^=studioHash>>16;
        float studioRandPhase=float(studioHash>>8)*(1./16777216.);
        studioHash^=0x63d83595u;studioHash^=studioHash>>16;studioHash*=0x7feb352du;studioHash^=studioHash>>15;studioHash*=0x846ca68bu;studioHash^=studioHash>>16;
        float studioRandAmp=float(studioHash>>8)*(1./16777216.);
        // Short decimetre gravity waves have broad directional support.
        // A bounded surrogate, not calibrated ECKV sea-state prediction.
        float studioAngle=studioBaseAngle+(studioRandAngle-.5)*1.40;
        float2 studioDir=float2(cos(studioAngle),sin(studioAngle));
        float studioLam=studioNomLam*lerp(.82,1.18,studioRandLam);
        float studioK=6.28318530718/studioLam;
        float studioOmega=sqrt(9.80665*studioK+.000072*studioK*studioK*studioK);
        float studioAlong=saturate(dot(studioDir,studioLocalAxis));
        float studioDirectional=sqrt(.06+.94*pow(studioAlong,.65));
        float studioAmp=studioNomAmp*sqrt(.6+.8*studioRandAmp)*studioDirectional;
        float studioW=studioWeights[studioCorner];
        studioEnergy+=studioAmp*studioAmp*studioW*studioW;
        // Only actual sampled upstream wet fetch attenuates short-wave
        // optical amplitude. Unknown grid fetch preserves regional fallback.
        float studioFetchGain=studioLocalValid?sqrt(saturate(1.-exp(-max(0.,studioFetchM)/(4.*studioLam)))):1.;
        studioAmp*=studioFetchGain;
        // Short moving envelope follows the nominal band group velocity.
        // Each corner's local phase uses its own direction and detuned k;
        // no spatial phase rotation driven by current wind or camera.
        float2 studioR=(studioF-studioOffsets[studioCorner])*studioSpacing;
        float studioPhase=studioK*dot(studioR,studioDir)-fmod((studioOmega-studioK*dot(studioDrift,studioDir))*t,6.28318530718)+6.28318530718*studioRandPhase;
        float2 studioGradW=float2(studioDX[studioCorner],studioDY[studioCorner]);
        float2 studioAC=studioDir*studioW;
        float2 studioAS=studioGradW/studioK;
        float studioFoot=max(abs(dot(ddx(p),studioDir)),abs(dot(ddy(p),studioDir)));
        float2 studioSide=float2(-studioDir.y,studioDir.x);
        float studioAcross=max(abs(dot(ddx(p),studioSide)),abs(dot(ddy(p),studioSide)));
        float studioResolved=1.-smoothstep(.16,.48,max(studioFoot/studioLam,studioAcross/studioSpacing));
        studioSpectrumSlope+=studioAmp*studioResolved*(studioAC*cos(studioPhase)+studioAS*sin(studioPhase));
        studioUnresolvedVariance+=.5*studioAmp*studioAmp*(dot(studioAC,studioAC)+dot(studioAS,studioAS))*(1.-studioResolved*studioResolved);
    }
}
// Normalize angular/phase amplitude ensemble only; do not undo actual fetch
// suppression or the accepted local wind-strength response.
float studioNormalize=studioResponse*min(2.5,sqrt(studioBaseEnergy/max(.000001,studioEnergy)));
slope+=studioNormalize*studioSpectrumSlope;
studioUnresolvedVariance*=studioNormalize*studioNormalize;
""".replace('@WL@',arr(WAVELENGTHS)).replace('@SL@',arr(SLOPES)).replace('@AN@',arr(BASE_ANGLES))
def patch(code):
    prior=prior_patch(code)
    if sha256(prior.encode()).hexdigest()!=PRIOR_SHA:raise ValueError('Exact local-air predecessor optical code differs')
    prior=once(prior,'float2 studioOpticalWind=wind;','float2 studioOpticalWind=wind;\nfloat studioFetchM=0.;')
    prior=once(prior,'float2 studioValue=0.;','float3 studioValue=0.;')
    prior=once(prior,'lerp(studioA.rg,studioB.rg,saturate(StudioLocalAirBlend))','lerp(studioA.rgb,studioB.rgb,saturate(StudioLocalAirBlend))')
    prior=once(prior,'if(studioLocalValid)studioOpticalWind=studioValue;','if(studioLocalValid){studioOpticalWind=studioValue.rg;studioFetchM=studioValue.b;}')
    start=prior.index('float studioU=length(studioOpticalWind);')
    end=prior.index('// Follow the same folded, advected packets as the stream.',start)
    return prior[:start]+SPECTRUM+'\n'+prior[end:]
def mix(x):
    x&=0xffffffff;x^=x>>16;x=(x*0x7feb352d)&0xffffffff;x^=x>>15;x=(x*0x846ca68b)&0xffffffff;x^=x>>16;return x
def random4(x,y,band):
    h=mix(x*0x8da6b343 ^ y*0xd8163841 ^ (band+1)*0xcb1ab31f);a=[(h>>8)/16777216]
    for salt in (0x9e3779b9,0xa511e9b3,0x63d83595):
        h=mix(h^salt);a.append((h>>8)/16777216)
    return a
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def smooth(x):x=max(0.,min(1.,x));return x*x*(3.-2.*x)
def witness(wind,time,p=(0.,0.),fetch=None,footprint=.001):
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
            som=1.-smooth((max(footprint/lam,footprint/spacing)-.16)/(.48-.16))
            sx+=amp*som*(ac[0]*math.cos(phase)+ass[0]*math.sin(phase));sy+=amp*som*(ac[1]*math.cos(phase)+ass[1]*math.sin(phase))
            local=.5*amp*amp*(dot(ac,ac)+dot(ass,ass));var+=local*(1.-som*som);resolved_var+=local*som*som;height_bound+=amp*abs(W)/k
    n=response*min(2.5,math.sqrt(base/max(.000001,energy)))
    return dict(slope=(sx*n,sy*n),unresolved_variance=var*n*n,resolved_variance=resolved_var*n*n,amplitude_bound_m=height_bound*n,transport=0.,foam=0.,wave_solved=False)
