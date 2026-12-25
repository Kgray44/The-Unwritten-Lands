"""Studio V3 finite directional optical wave packets; no transport or displacement."""
from hashlib import sha256
import math
from StudioInlandWaterV2 import (ORIGINAL_PACKAGE, ORIGINAL_ASSET_SHA, ORIGINAL_CODE_SHA,
    original_normalize, once, smoothstep, decoded_flow, extract_surface,
    graph_differences, patch as patch_v2, CAPILLARY_GRAVITY as V2_BLOCK,
    WAVELENGTHS as V2_WAVELENGTHS,SLOPES as V2_SLOPES)
DERIVATIVE_PACKAGE='/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterV3'
# Equal summed squared slope per V2 band, split into independent directions,
# detuned wavelengths and finite overlapping packets. No new wind strength.
GROUPS=((.9,1.1),(.91,1.09),(.9,1.1),(.82,1.03,1.18),(.85,1.01,1.19))
DIRECTIONS=((-1.05,.58),(-.72,1.08),(-.44,.87),(-1.10,-.18,.68),(-.83,.24,1.13))
WAVELENGTHS=tuple(w*q for w,g in zip(V2_WAVELENGTHS,GROUPS) for q in g)
SLOPES=tuple(a/math.sqrt(len(g)) for a,g in zip(V2_SLOPES,GROUPS) for q in g)
ANGLES=tuple(a for g in DIRECTIONS for a in g)
def arr(x):return '{'+','.join(f'{v:.10f}' for v in x)+'}'
BLOCK=r"""
// Studio V3: bounded directional gravity-capillary optical packets.
// Finite support overlapping smooth windows; unit summed squared envelope
// weights preserve expected independent-wave energy. No solved transport,
// displacement, flow speed, discharge, wave geometry or whitewater.
float studioU=length(wind);
float studioResponse=smoothstep(.25,4.5,studioU);
float2 studioAxis=wind/max(studioU,.001);
float2 studioCross=float2(-studioAxis.y,studioAxis.x);
float studioUnresolvedVariance=0.;
float studioWavelengths[12]=@WL@;
float studioSlopes[12]=@SL@;
float studioAngles[12]=@AN@;
[unroll] for(int studioWave=0;studioWave<12;++studioWave)
{
    float studioLam=studioWavelengths[studioWave];
    float studioK=6.28318530718/studioLam;
    float studioOmega=sqrt(9.80665*studioK+.000072*studioK*studioK*studioK);
    float studioGroup=(9.80665+3.*.000072*studioK*studioK)/(2.*studioOmega);
    float2 studioDir=studioAxis*cos(studioAngles[studioWave])+studioCross*sin(studioAngles[studioWave]);
    float2 studioSide=float2(-studioDir.y,studioDir.x);
    float studioLong=studioLam*(10.+float(studioWave%3));
    float studioWide=studioLam*(5.+float(studioWave%4));
    float2 studioCellPosition=float2((dot(p,studioDir)-studioGroup*t)/studioLong,dot(p,studioSide)/studioWide);
    float2 studioCell=floor(studioCellPosition),studioF=frac(studioCellPosition);
    float2 studioQ=studioF*studioF*(3.-2.*studioF);
    // Cosine windows over smoothstep coordinates have zero derivative at
    // both boundaries. Neighbor identities are continuous across cells.
    float2 studioTheta=1.57079632679*studioQ;
    float2 studioH=cos(studioTheta),studioJ=sin(studioTheta);
    float2 studioDT=9.42477796077*studioF*(1.-studioF);
    float2 studioDH=-studioJ*studioDT,studioDJ=studioH*studioDT;
    float4 studioWeights=float4(studioH.x*studioH.y,studioJ.x*studioH.y,studioH.x*studioJ.y,studioJ.x*studioJ.y);
    float4 studioDX=float4(studioDH.x*studioH.y,studioDJ.x*studioH.y,studioDH.x*studioJ.y,studioDJ.x*studioJ.y)/studioLong;
    float4 studioDY=float4(studioH.x*studioDH.y,studioJ.x*studioDH.y,studioH.x*studioDJ.y,studioJ.x*studioDJ.y)/studioWide;
    float4 studioCX=studioCell.x+float4(0.,1.,0.,1.);
    float4 studioCY=studioCell.y+float4(0.,0.,1.,1.);
    // Independent phase per corner/wave, deterministic world coordinates;
    // phase resets occur only at zero envelope weight.
    float4 studioSeeds=studioCX*12.9898+studioCY*78.233+float(studioWave)*37.719;
    float4 studioPacketPhase=6.28318530718*frac(sin(studioSeeds)*43758.5453);
    float4 studioPC=cos(studioPacketPhase),studioPS=sin(studioPacketPhase);
    float studioC=dot(studioWeights,studioPC),studioS=dot(studioWeights,studioPS);
    float2 studioGradC=studioDir*dot(studioDX,studioPC)+studioSide*dot(studioDY,studioPC);
    float2 studioGradS=studioDir*dot(studioDX,studioPS)+studioSide*dot(studioDY,studioPS);
    // Exact spatial gradient of the represented packet height carrier:
    // eta = (slopeAmplitude/k)*(C*sin(phi)+S*cos(phi)). This is only an
    // optical slope, not a displaced surface or solved water velocity.
    float2 studioAC=studioDir*studioC+studioGradS/studioK;
    float2 studioAS=-studioDir*studioS+studioGradC/studioK;
    float studioPhase=studioK*dot(p,studioDir)-studioOmega*t;
    float studioSlope=studioResponse*studioSlopes[studioWave];
    float studioFootprint=max(abs(dot(ddx(p),studioDir)),abs(dot(ddy(p),studioDir)));
    float studioAcross=max(abs(dot(ddx(p),studioSide)),abs(dot(ddy(p),studioSide)));
    float studioFilter=max(studioFootprint/studioLam,studioAcross/studioWide);
    float studioResolved=1.-smoothstep(.16,.48,studioFilter);
    slope+=studioSlope*studioResolved*(studioAC*cos(studioPhase)+studioAS*sin(studioPhase));
    float studioLocalVariance=.5*studioSlope*studioSlope*(dot(studioAC,studioAC)+dot(studioAS,studioAS));
    studioUnresolvedVariance+=studioLocalVariance*(1.-studioResolved*studioResolved);
}
""".replace('@WL@',arr(WAVELENGTHS)).replace('@SL@',arr(SLOPES)).replace('@AN@',arr(ANGLES))
def patch(code):
    v2=patch_v2(code)
    if sha256(v2.encode()).hexdigest()!='1a411bceff53642b71b906184fb787b6d9089ba1f6ced81acbf6cb10d9fae953':raise ValueError('Exact actual V2 source differs')
    return once(v2,V2_BLOCK,BLOCK)
def packet(wave,x,y,L,W):
    cx,cy=math.floor(x),math.floor(y);f=(x-cx,y-cy)
    theta=tuple(math.pi/2*v*v*(3-2*v) for v in f)
    h,j=tuple(math.cos(v) for v in theta),tuple(math.sin(v) for v in theta)
    dt=tuple(3*math.pi*v*(1-v) for v in f)
    dh,dj=tuple(-j[i]*dt[i] for i in range(2)),tuple(h[i]*dt[i] for i in range(2))
    weights=(h[0]*h[1],j[0]*h[1],h[0]*j[1],j[0]*j[1])
    dx=(dh[0]*h[1]/L,dj[0]*h[1]/L,dh[0]*j[1]/L,dj[0]*j[1]/L)
    dy=(h[0]*dh[1]/W,j[0]*dh[1]/W,h[0]*dj[1]/W,j[0]*dj[1]/W)
    phases=[]
    for a,b in ((0,0),(1,0),(0,1),(1,1)):
        q=math.sin((cx+a)*12.9898+(cy+b)*78.233+wave*37.719)*43758.5453
        phases.append(2*math.pi*(q-math.floor(q)))
    pc,ps=tuple(math.cos(v) for v in phases),tuple(math.sin(v) for v in phases)
    dot=lambda a,b:sum(x*y for x,y in zip(a,b))
    return dict(C=dot(weights,pc),S=dot(weights,ps),CX=dot(dx,pc),CY=dot(dy,pc),SX=dot(dx,ps),SY=dot(dy,ps),weight_energy=dot(weights,weights))
def witness(wind,time,p=(0.,0.),footprint=.001,base_rough=.115):
    u=math.hypot(*wind);response=smoothstep(.25,4.5,u);axis=tuple(x/max(u,.001) for x in wind);cross=(-axis[1],axis[0]);sx=sy=variance=resolved_var=height=0.
    max_height=0.
    for i,(lam,amp,ang) in enumerate(zip(WAVELENGTHS,SLOPES,ANGLES)):
        k=2*math.pi/lam;omega=math.sqrt(9.80665*k+.000072*k**3);group=(9.80665+3*.000072*k*k)/(2*omega)
        d=tuple(axis[j]*math.cos(ang)+cross[j]*math.sin(ang) for j in range(2));side=(-d[1],d[0])
        L=lam*(10+i%3);W=lam*(5+i%4)
        c=packet(i,(sum(p[j]*d[j] for j in range(2))-group*time)/L,sum(p[j]*side[j] for j in range(2))/W,L,W)
        ac=tuple(d[j]*c['C']+(d[j]*c['SX']+side[j]*c['SY'])/k for j in range(2));a_s=tuple(-d[j]*c['S']+(d[j]*c['CX']+side[j]*c['CY'])/k for j in range(2))
        phase=k*sum(p[j]*d[j] for j in range(2))-omega*time
        a=response*amp;f=1.-smoothstep(.16,.48,max(footprint/lam,footprint/W))
        sx+=a*f*(ac[0]*math.cos(phase)+a_s[0]*math.sin(phase));sy+=a*f*(ac[1]*math.cos(phase)+a_s[1]*math.sin(phase))
        local=.5*a*a*(sum(v*v for v in ac)+sum(v*v for v in a_s));variance+=local*(1-f*f);resolved_var+=local*f*f
        height+=a/k*(c['C']*math.sin(phase)+c['S']*math.cos(phase))
        max_height+=2*a/k
    return dict(slope=(sx,sy),optical_height_m=height,unresolved_variance=variance,resolved_rms=math.sqrt(resolved_var),roughness=(base_rough**4+variance)**.25,maximum_wave_amplitude_m=max_height,transport=0.,foam=0.)
