"""Studio-only V2 water optical source. No asset writes, transport or displacement.

The original graph is an exact actual native binary/HLSL pin. V1 remains
unchanged. Decode the neutral quantized UNorm sample accurately, preserve
actual local contact/rain, and use bounded wind-driven gravity-capillary
normal bands plus footprint-filtered microfacet roughness.
"""
from hashlib import sha256
from pathlib import Path
import math
from StudioInlandWater import ORIGINAL_PACKAGE,ORIGINAL_ASSET_SHA,ORIGINAL_CODE_SHA,original_normalize,once,smoothstep
DERIVATIVE_PACKAGE='/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterV2'
# Native FColor stores linear UNorm8; both codes bracketing .5 represent a
# neutral encoded component. Do not turn their ±1/510 quantization into a
# normalized current direction. Actual later wadeDelta is independent.
UNORM_NEUTRAL=.5/255.+1.e-5
WAVELENGTHS=(.078,.155,.29,.46,.68)
SLOPES=(.025,.042,.055,.048,.033)
ANGLES=(-.48,.32,-.19,.09,.41)
CAPILLARY_GRAVITY=r'''
// Studio V2: actual wind-driven normal bands; no displaced water geometry,
// transport, discharge, whitewater or solved waves in the water column.
// SI gravity-capillary dispersion, modest fetch-limited amplitudes. Even
// fully resolved, the five bands have bounded total surface relief ~1cm.
float studioU=length(wind);
float studioResponse=smoothstep(.25,4.5,studioU);
float2 studioAxis=wind/max(studioU,.001);
float2 studioCross=float2(-studioAxis.y,studioAxis.x);
float studioUnresolvedVariance=0.;
float studioWavelengths[5]={.078,.155,.29,.46,.68};
float studioSlopes[5]={.025,.042,.055,.048,.033};
float studioAngles[5]={-.48,.32,-.19,.09,.41};
[unroll] for(int studioWave=0;studioWave<5;++studioWave)
{
    float studioK=6.28318530718/studioWavelengths[studioWave];
    float studioOmega=sqrt(9.80665*studioK+.000072*studioK*studioK*studioK);
    float2 studioDir=studioAxis*cos(studioAngles[studioWave])+studioCross*sin(studioAngles[studioWave]);
    float studioPhase=studioK*dot(p,studioDir)-studioOmega*t+float(studioWave)*1.73;
    float studioSlope=studioResponse*studioSlopes[studioWave];
    float studioFootprint=max(abs(dot(ddx(p),studioDir)),abs(dot(ddy(p),studioDir)));
    float studioResolved=1.-smoothstep(.16,.48,studioFootprint/studioWavelengths[studioWave]);
    slope+=studioDir*(studioSlope*studioResolved*cos(studioPhase));
    // Redistribute unresolved slope energy to the lobe rather than render
    // high-frequency flashing normals. This is a bounded effective-microfacet
    // approximation, not a claim to the infinite theoretical GGX variance.
    studioUnresolvedVariance+=.5*studioSlope*studioSlope*(1.-studioResolved*studioResolved);
}
'''

def extract_surface(path):
    blob=Path(path).read_bytes()
    if sha256(blob).hexdigest()!=ORIGINAL_ASSET_SHA:raise ValueError('Unexpected actual original binary')
    marker=b'float2 p = PositionCm.xy*.01;'
    if blob.count(marker)!=1:raise ValueError('Original HLSL field identity differs')
    at=blob.index(marker);start=blob.rfind(b'\0',0,at)+1;end=blob.index(b'\0',at)
    code=original_normalize(blob[start:end].decode('utf8'))
    if sha256(code.encode()).hexdigest()!=ORIGINAL_CODE_SHA:raise ValueError('Exact native original HLSL differs')
    return code

def patch(code):
    code=original_normalize(code)
    if sha256(code.encode()).hexdigest()!=ORIGINAL_CODE_SHA:raise ValueError('Unexpected actual original material source')
    code=once(code,'float2 flow = (VertexData.rg-.5)*4.*wetScale;', '''
// Native UNorm8 has no exact .5 sample. Suppress only the two quantization
// bins representing neutral; preserve any encoded genuine nonneutral flow.
float2 studioEncodedFlow=VertexData.rg-.5;
float studioNeutral=.5/255.+.00001;
studioEncodedFlow.x=abs(studioEncodedFlow.x)<=studioNeutral?0.:studioEncodedFlow.x;
studioEncodedFlow.y=abs(studioEncodedFlow.y)<=studioNeutral?0.:studioEncodedFlow.y;
float2 flow=studioEncodedFlow*4.*wetScale;'''.strip())
    code=once(code,'slope *= Relief*(.042+.072*swift)*(.54+.46*closeDetail);',
        'slope *= Relief*(.042+.072*swift)*(.54+.46*closeDetail);\n// No transport foam in the unsolved neutral film; later actual rain/contact disturbances remain.\nfoam *= smoothstep(.025,.25,speed);\n'+CAPILLARY_GRAVITY)
    code=once(code,'SurfaceRough=saturate(baseRough+.34*foam+.061*rain-.093*sparkle);',
        '// UE perceptual roughness maps to alpha=roughness^2. Combine bounded unresolved\n// slope energy in alpha^2, then map back to perceptual roughness.\nfloat studioAlpha=baseRough*baseRough;\nfloat studioRough=pow(max(.000001,studioAlpha*studioAlpha+studioUnresolvedVariance),.25);\nSurfaceRough=saturate(studioRough+.34*foam+.061*rain-.093*sparkle);')
    return code

def decoded_flow(rg,wet_scale=1.):
    return tuple(0. if abs(x-.5)<=UNORM_NEUTRAL else 4.*(x-.5)*wet_scale for x in rg)

def witness(wind,time,p=(0.,0.),footprint=.001,base_rough=.115):
    u=math.hypot(*wind);response=smoothstep(.25,4.5,u);axis=tuple(x/max(u,.001) for x in wind);cross=(-axis[1],axis[0]);sx=sy=variance=amplitude=rms_resolved=0.
    for i,(lam,amp,ang) in enumerate(zip(WAVELENGTHS,SLOPES,ANGLES)):
        k=2*math.pi/lam;omega=math.sqrt(9.80665*k+.000072*k**3);d=tuple(axis[j]*math.cos(ang)+cross[j]*math.sin(ang) for j in range(2));phase=k*sum(p[j]*d[j] for j in range(2))-omega*time+i*1.73
        a=response*amp;resolved=1.-smoothstep(.16,.48,footprint/lam);sx+=d[0]*a*resolved*math.cos(phase);sy+=d[1]*a*resolved*math.cos(phase);variance+=.5*a*a*(1-resolved*resolved);rms_resolved+=.5*a*a*resolved*resolved;amplitude+=a/k
    return dict(slope=(sx,sy),unresolved_variance=variance,resolved_rms=math.sqrt(rms_resolved),roughness=(base_rough**4+variance)**.25,maximum_wave_amplitude_m=amplitude,transport=0.,foam=0.)

def graph_differences(original,duplicate,allow_surface_patch=True):
    """Exact graph structural comparison from qualified native V1 author."""
    ignored={'raw_expression_names'}
    if allow_surface_patch:ignored.add('source_code_sha256')
    return {k:{'original':original.get(k),'duplicate':duplicate.get(k)} for k in sorted((original.keys()|duplicate.keys())-ignored) if k not in original or k not in duplicate or original[k]!=duplicate[k]}
