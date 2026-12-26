"""Source-only shallow shoreline optical damping for actual V6.
Uses existing verified native depth encoding; no flow, foam or geometry change.
"""
from hashlib import sha256
from math import pi,sqrt,tanh,isfinite
V6_PACKAGE="/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterPixelFootprint"
V6_ASSET_SHA="ccb8152742865e187bc1801f8af060c436175a8cf8892251ff07d236af7e955d"
V6_CODE_SHA="422b311eba5d1b1f25b80e6e4d47572717167ccb3db00192d6e44505550db052"
DERIVATIVE_PACKAGE="/Game/UnwrittenLands/Environment/M_WildwoodStudioInlandWaterShoreDepth"
DEPTH_SATURATION_M=.11 # native hydraulic witness Color.B=round(clamp(depth/.11)*255)
def smooth(x):
    x=max(0.,min(1.,x)); return x*x*(3.-2.*x)
def gain(depth_m,wavelength_m):
    if not isfinite(depth_m+wavelength_m) or depth_m<0 or wavelength_m<=0:raise ValueError("Invalid optical input")
    h=min(depth_m,DEPTH_SATURATION_M)
    k=2*pi/wavelength_m
    shallow=sqrt(max(0.,min(1.,tanh(k*h)/tanh(k*DEPTH_SATURATION_M))))
    feather=smooth((h-.075)/.035)
    return shallow*(1.-feather)+feather
OLD="studioAmp*=studioFetchGain;"
NEW="""studioAmp*=studioFetchGain;
        // Actual native water vertex B holds min(depth_m/0.11,1).
        // The saturated value gives only a depth lower bound; do not infer
        // bathymetry or current beyond it. A finite-depth-inspired optical
        // attenuation reduces the gravity/capillary ripple envelope in the
        // last shallow centimetres, with a C1 join to untouched deeper V6.
        float studioShoreDepthM=.11*saturate(water);
        float studioDepthTransfer=sqrt(saturate(tanh(studioK*studioShoreDepthM)/tanh(studioK*.11)));
        float studioDepthEnvelope=lerp(studioDepthTransfer,1.,smoothstep(.075,.11,studioShoreDepthM));
        studioAmp*=studioDepthEnvelope;"""
def patch(code):
    if sha256(code.encode()).hexdigest()!=V6_CODE_SHA:raise ValueError("Exact native V6 HLSL required")
    if code.count(OLD)!=1:raise ValueError("Exact single spectrum amplitude operation required")
    # Existing energy normalization precedes the depth attenuation, so it
    # cannot restore the lost near-bed amplitude. Resolved slope and
    # unresolved variance both naturally use the same later studioAmp.
    return code.replace(OLD,NEW,1)
