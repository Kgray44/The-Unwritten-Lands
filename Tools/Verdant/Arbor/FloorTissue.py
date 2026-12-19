"""Opaque, two-sided forest-floor tissue. UV bands select physical detail."""
from Tissue import LIMIT
from WindField import FIELD
from FootGrass import CONTACT, SCALARS, VECTORS


SURFACE = """
float2 w = fwidth(UV);
float detail = 1.-smoothstep(.018,.103,w.x+w.y);
float3 c = Pigment.rgb;
float2 slope = 0.;
float rough = .79;
float back = 1.-step(0.,Facing);
float trans = 0.;
if (UV.x>=4. && UV.x<7.5) {
    float x = UV.x-(UV.x>5.5 ? 6.5 : 4.5);
    float y = UV.y;
    float vein = 1.-smoothstep(.015,.061,abs(x));
    float rib = abs(frac(10.*y-abs(x)*2.95)-.5);
    float2 dotUV = float2(frac(y*8.+.5)-.5,(abs(x)-.27)*4.);
    float sori = step(5.5,UV.x)*back*detail*(1.-smoothstep(.192,.34,length(dotUV)));
    c *= (1.+detail*(.44*vein+.105*(1.-smoothstep(.02,.15,rib))))*(1.+.18*back);
    c = lerp(c,float3(.067,.032,.013),sori);
    slope = detail*float2(.34*x,.072*rib);
    rough = .53+.13*back;
    trans = Transmission*(.84-.36*vein)*(1.-sori);
} else if (UV.x>=8. && UV.x<11.5) {
    // Rounded cushion breaks into minute erect leaves near the camera.
    float a = UV.x*6.2831853;
    float v = UV.y;
    float grain = sin(52.*a+cos(v*94.))*cos(137.*v+sin(a*32.));
    float fine = 1.-smoothstep(.003,.016,w.x+w.y);
    c *= 1.+fine*.21*grain;
    slope = fine*float2(.22*grain,.26*sin(a*34.+56.*v));
    trans = UV.x>9.5 ? .28*Transmission : 0.;
} else if (UV.x>=12. && UV.x<13.5) {
    float a = UV.x*6.2831853;
    float pleat = sin(19.*a+sin(UV.y*13.));
    float veins = abs(frac(33.*UV.x+.79*pleat)-.5);
    c *= lerp(1.+detail*.17*pleat,1.7-detail*.9*smoothstep(.34,.5,veins),back);
    slope = detail*float2(.32*pleat,.23*cos(11.*a+17.*UV.y));
    rough = .91;
} else if (UV.x>=14. && UV.x<19.5) {
    float rippleCap = cos(6.2831853*28.*UV.x);
    float stria = detail*(1.-smoothstep(.12,.63,UV.y))*rippleCap;
    if (UV.x<15.5) {
        slope.x = .16*stria;
        c *= 1.+.12*stria;
        rough = .37;
    } else {
        if (UV.x>17.5) c *= lerp(float3(1.,1.,1.),float3(1.,.36,.12),smoothstep(18.67,18.96,UV.x));
        rough = .68;
        trans = .48*Transmission;
    }
} else if (UV.x>=20. && UV.x<21.5) {
    float x = abs(UV.x-20.5);
    float lateral = abs(frac(8.*UV.y-4.*x)-.5);
    float rib = detail*(1.-smoothstep(.012,.047,x)+.37*(1.-smoothstep(.01,.12,lateral)));
    c *= (1.+.33*rib)*lerp(float3(1.,1.,1.),float3(1.23,1.19,1.29),back);
    slope = detail*float2(.23*(UV.x-20.5),.12*lateral);
    rough = .54+.17*back;
    trans = Transmission*(.91-.32*rib);
} else if (UV.x>=22. && UV.x<23.5) {
    float bloom = .48+.16*cos(6.2831853*(UV.x*5.+UV.y*.7));
    c *= 1.+bloom*smoothstep(.04,.37,UV.y);
    rough = .66;
} else if (UV.x>=24. && UV.x<25.5) {
    float vein = detail*sin(67.*(UV.x-24.5)+6.*UV.y);
    c *= 1.+.09*vein+.24*back;
    slope.x = .078*vein;
    trans = Transmission;
    rough = .62;
} else if (UV.x>=26.) {
    float rib = detail*sin(62.831853*UV.x);
    c *= (1.+.11*rib)*lerp(float3(1.,1.,1.),float3(1.12,1.17,1.31),back);
    slope.x = detail*(UV.x-(UV.x<27.5 ? 26.5 : 28.5))*.24+.036*rib;
    rough = UV.x<27.5 ? .58 : .81;
    trans = Transmission*(UV.x<27.5 ? .73 : .44);
}
float wet = saturate(Wetness);
float3 color = saturate(c*(.94+.12*Randomness)*(1.-.28*wet));
Fibre = normalize(float3(slope,1.));
Grain = clamp(rough-.27*wet,.21,.95);
Glow = color*trans*float3(1.16,1.,.71);
return color;
"""

# Grass contact points come from Shore. Project them onto ONE root per
# clump so detached blades and flowers do not respond to different feet.
SWAY = """
if (Compliance<=0. || Response<=0. || Flex<=0. || LocalCm.z<=0.) return 0.;
float speed = length(Wind.xy);
if (speed<.001 && GrassLegCount<.5 && GrassPrintCount<.5) return 0.;
FDFMatrix frameArbor = GetInstanceToWorldDF(Parameters);
float2 centre = frameArbor.M[3].xy + frameArbor.PostTranslation.xy;
float distanceCm = distance(EyeCm.xy,centre);
float farFade = 1.-smoothstep(950.,2200.,distanceCm);
if (farFade<=0.) return 0.;
float3 motion = 0.;
[branch] if (speed>=.001) {
float2 dir = Wind.xy/speed;
float2 side = float2(-dir.y,dir.x);
float seconds = Clock+Epoch;
""" + FIELD + """
float drive = saturate(speed/16.) * saturate(Response*Compliance);
float gust = front*saturate(Wind.z);
float phase = Randomness*6.283185;
float t = seconds-dot(centre,dir)/1180.;
float nearFade = 1.-smoothstep(260.,740.,distanceCm);
float reach = saturate(LocalCm.z/max(HeightCm,1.));
float a = phase+dot(LocalCm,float3(.021,-.015,.032));
float arc = Flex*(.63+.34*sin(3.27*t+a)+.29*eddy);
float quiver = nearFade*Flex*(.32*ripple+.24*sin(14.61*t+2.*a));
float2 bend = dir*3.45*arc+side*(quiver+.74*arc);
motion = float3(bend,quiver-.38*reach*arc)*drive*(.73+.58*gust)*farFade;
}
[branch] if (GrassLegCount>.5 || GrassPrintCount>.5) {
    FDFMatrix plantFrame = frameArbor;
    float3x3 axes = (float3x3)plantFrame.M;
    float3 rel = axes[2]*LocalCm.z;
    float weight = 1.17*Flex*farFade*saturate(Compliance*Response);
    float3 bend = motion;
""" + CONTACT + """
    float3 up = axes[2]/max(length(axes[2]),.0001);
    motion = bend-up*dot(bend-motion,up);
}
""" + LIMIT.replace("-34.,-34.,-7.", "-4.,-4.,-1.5").replace("34.,34.,7.", "4.,4.,1.5")
