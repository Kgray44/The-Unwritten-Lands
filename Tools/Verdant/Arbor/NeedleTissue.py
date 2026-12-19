"""One packed shoot texture for all A1C forms and shadow permutations."""
from Tissue import SWAY

SAMPLE = """
float2 st = float2(.5*(UV.x-(UV.x>7.5 ? 7. : 6.)),UV.y);
float4 spray = Texture2DSample(Needles,NeedlesSampler,st);
"""
MASK = SAMPLE + """
return (UV.x>=5.5 && UV.x<9.5) ? spray.a : 1.;
"""

SURFACE = SAMPLE + """
float3 c = Pigment.rgb;
float2 slope = 0.;
float rough = .8;
float trans = 0.;
float2 width = fwidth(UV);
if (UV.x<1.5) {
    float fine = 1.-smoothstep(.002,.027,width.x+.45*width.y);
    // Finer, low-contrast plates interrupted by vertical fibres. Periodic U.
    float a = 6.2831853*UV.x;
    float v = UV.y;
    float drift = .41*sin(a*7.+v*10.)+.32*sin(11.*a-18.*v);
    float2 xy = float2(47.*UV.x+drift,22.*v+.42*sin(13.*a+9.*v));
    xy.x -= floor(xy.x/47.)*47.;
    xy.y += .67*frac(floor(xy.x)*.618);
    float2 d = frac(xy)-.5;
    float groove = smoothstep(.32,.5,abs(d.x)+.17*abs(d.y));
    float plate = frac(dot(floor(xy),float2(.413,.576)));
    float fibre = sin(97.*a+4.*drift+17.*v);
    c *= float3(.77,.86,.92)*(.94+.09*sin(5.*a+v*4.)+
         fine*(.23*(plate-.5)-.23*groove+.068*fibre));
    slope = fine*float2(.12*fibre+.24*d.x,.13*d.y);
    rough += .074*groove;
} else if (UV.x>5.5) {
    float3 sampleRGB = UV.x>9.5 ? float3(.68,0.,.5) : spray.rgb;
    float wood = saturate(sampleRGB.g*1.17);
    float light = .48+.76*sampleRGB.r;
    c = lerp(c*light, float3(.089,.049,.023)*light,wood);
    c *= Facing>0. ? float3(.85,.94,.99) : float3(.91,.98,1.04);
    slope = float2((sampleRGB.b-.5)*.69,(sampleRGB.r-.56)*.37);
    rough = .7+.08*wood;
    trans = Transmission*(1.-wood);
}
float3 result = saturate(c*(.94+.10*Randomness)*(1.-.21*saturate(Wetness)));
Glow = result*trans*float3(.77,.94,1.06);
Fibre = normalize(float3(slope,1.));
Grain = clamp(rough-.27*saturate(Wetness),.3,.95);
return result;
"""
