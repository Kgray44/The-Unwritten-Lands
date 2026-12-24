"""Source-bound derivative of an actual authored inland Single Layer Water.
No native flow, WPO, depth, or global lighting changes. Source-only transforms.
"""
from hashlib import sha256
import math
ORIGINAL_PACKAGE='/Game/UnwrittenLands/Environment/M_RiverOutlet'
DERIVATIVE_PACKAGE='/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWater'
ORIGINAL_ASSET_SHA='d201eff9926d2000ab6f883f48d8b4f57110a2f4dd9c9b2636a096317c018738'
ORIGINAL_CODE_SHA='5fe15a28ac3adae0848035261161bdf28dda0d4aa091c82e852f512acbd0f904'
CAPILLARY=r'''
// Studio: no artificial current. Tiny wind-driven free surface waves are
// independent of transported current; genuine zero wind produces zero slope.
// SI capillary-gravity dispersion omega^2 = g*k + (sigma/rho)*k^3.
// Short wavelengths, conservative fetch-limited amplitudes; no WPO.
float studioU=length(wind);
float studioResponse=smoothstep(.2,5.,studioU);
float2 studioAxis=wind/max(studioU,.001);
float2 studioCross=float2(-studioAxis.y,studioAxis.x);
float studioUnresolvedVariance=0.;
float studioWavelengths[3]={.062,.101,.177};
float studioWeights[3]={.41,.38,.21};
float studioAngles[3]={-.38,.18,.52};
[unroll] for(int studioWave=0;studioWave<3;++studioWave)
{
    float studioK=6.28318530718/studioWavelengths[studioWave];
    float studioOmega=sqrt(9.80665*studioK+.000072*studioK*studioK*studioK);
    float2 studioDir=studioAxis*cos(studioAngles[studioWave])+studioCross*sin(studioAngles[studioWave]);
    float studioPhase=studioK*dot(p,studioDir)-studioOmega*t+float(studioWave)*1.73;
    float studioSlope=.105*studioResponse*studioWeights[studioWave];
    float studioFootprint=max(abs(dot(ddx(p),studioDir)),abs(dot(ddy(p),studioDir)));
    float studioResolved=1.-smoothstep(.24,.68,studioFootprint/studioWavelengths[studioWave]);
    // Preserve expected slope variance when the ripple is subpixel, but do
    // not render high-frequency normals that flicker with camera or time.
    slope+=studioDir*(studioSlope*studioResolved*cos(studioPhase));
    studioUnresolvedVariance+=.5*studioSlope*studioSlope*(1.-studioResolved*studioResolved);
}
'''

def once(code,before,after):
    if code.count(before)!=1:raise ValueError('Exact authored marker differs: '+before[:64])
    return code.replace(before,after)

def original_normalize(s):return s.replace('\r','').strip()
def patch(code):
    code=original_normalize(code)
    if sha256(code.encode()).hexdigest()!=ORIGINAL_CODE_SHA:raise ValueError('Unexpected actual original material source')
    code=once(code,'slope *= Relief*(.042+.072*swift)*(.54+.46*closeDetail);',
        'slope *= Relief*(.042+.072*swift)*(.54+.46*closeDetail);\n// Transport foam requires actual transport; local rain/leg/wake effects remain separate.\nfoam *= smoothstep(.025,.25,speed);\n'+CAPILLARY)
    code=once(code,'SurfaceRough=saturate(baseRough+.34*foam+.061*rain-.093*sparkle);',
        '// Bounded unresolved slope energy contributes to microfacet roughness.\nfloat studioRough=sqrt(baseRough*baseRough+studioUnresolvedVariance);\nSurfaceRough=saturate(studioRough+.34*foam+.061*rain-.093*sparkle);')
    return code

def smoothstep(a,b,x):
    q=max(0.,min(1.,(x-a)/(b-a)));return q*q*(3.-2.*q)
def witness(wind,time,p=(0.,0.),footprint=.001):
    """Independent numeric mirror of capillary-only math, no current/foam."""
    u=math.hypot(*wind); response=smoothstep(.2,5.,u);axis=tuple(x/max(u,.001) for x in wind);cross=(-axis[1],axis[0]);sx=sy=var=0.;total=0.
    for i,(lam,weight,angle) in enumerate(zip((.062,.101,.177),(.41,.38,.21),(-.38,.18,.52))):
        k=2*math.pi/lam;omega=math.sqrt(9.80665*k+.000072*k**3);d=tuple(axis[j]*math.cos(angle)+cross[j]*math.sin(angle) for j in range(2));phase=k*sum(p[j]*d[j] for j in range(2))-omega*time+i*1.73
        a=.105*response*weight; q=1.-smoothstep(.24,.68,footprint/lam);sx+=d[0]*a*q*math.cos(phase);sy+=d[1]*a*q*math.cos(phase);var+=.5*a*a*(1-q*q);total+=a/k
    return dict(slope=(sx,sy),unresolved_variance=var,roughness=math.sqrt(.115**2+var),maximum_wave_amplitude_m=total,transport=0.,foam=0.)

def graph_differences(original,duplicate,allow_surface_patch=True):
    """Compare graph structure, including source pin indices and output names.
    UObject spelling can change on duplicate or reload; raw names remain evidence.
    Excluding code hash is allowed only after the exact bound shader patch check.
    """
    ignored={'raw_expression_names'}
    if allow_surface_patch:ignored.add('source_code_sha256')
    return {k:{'original':original.get(k),'duplicate':duplicate.get(k)}
            for k in sorted((original.keys()|duplicate.keys())-ignored)
            if k not in original or k not in duplicate or original[k]!=duplicate[k]}
