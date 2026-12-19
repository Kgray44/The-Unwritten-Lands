"""Sugar maple material graphs. Consume the same world gust as the spruce."""
from Tissue import COAST, LIMIT

# On real near leaves, fine outline is geometry. Above the close branches
# the same leaf pairs read as a tapered spray with broad palmate margins.
MASK = """
if (UV.x < 5.5 || UV.x > 9.5) return 1.;
float x = UV.x-(UV.x>7.5 ? 8.5 : 6.5);
float2 footprint = fwidth(UV);
float resolve = (1.-step(7.5,UV.x))*(1.-smoothstep(.035,.18,footprint.x+footprint.y));
float reach = abs(x);
float row = UV.y*(4.+Randomness) - reach*1.18;
float across = frac(row)-.5;
float2 leaf = float2(across*1.94,(reach-.23)*3.74);
float r2 = dot(leaf,leaf);
float2 n = leaf*rsqrt(max(.0001,r2));
float y2 = n.y*n.y;
float lobes = n.y*(16.*y2*y2-20.*y2+5.);
float edge = .92+.25*lobes-r2;
float blade = max(.036-reach,edge);
return saturate(.5+3.*lerp(.44-reach,blade,resolve));
"""

SURFACE = """
float3 c = Pigment.rgb;
float2 width = fwidth(UV);
float detail = 1.-smoothstep(.009,.077,width.x+width.y);
float2 slope = 0.;
float scatter = 0.;
float rough = .8;
if (UV.x<1.5) {
    float a = 6.2831853*UV.x;
    float t = UV.y;
    float ridge = 21.*UV.x+.41*sin(4.*a+t*8.)+.16*sin(12.*a-6.*t);
    float shelf = sin(17.*t+sin(9.*a)+4.*a);
    float cut = frac(ridge+.063*shelf)-.5;
    float crease = smoothstep(.29,.49,abs(cut));
    float broken = .53+.41*sin(a*8.+t*23.);
    float age = saturate(PlateDepth);
    c *= 1.+detail*age*(.14*shelf-.51*crease+.15*broken);
    slope = detail*age*float2(.37*cut+.17*sign(cut)*crease,.09*shelf);
    rough += .09*age*crease;
} else if (UV.x>5.5) {
    float x = UV.x-(UV.x>9.5 ? 10.5 : (UV.x>7.5 ? 8.5 : 6.5));
    float y = UV.y;
    float branch = 0.;
    if (UV.x>9.5) {
        // Several major veins radiate from the petiole, then fork.
        float d = min(abs(x),min(abs(abs(x)-.55*y),abs(abs(x)-1.92*y)*.55));
        float minor = abs(frac(y*17.-abs(x)*8.)-.5);
        branch = detail*(1.-smoothstep(.004,.021,d)+.28*(1.-smoothstep(.01,.13,minor)));
        slope = detail*float2(.22*x,.067*minor);
    } else if (UV.x<7.5) {
        float band = frac(y*(4.+Randomness)-abs(x)*1.18)-.5;
        c *= 1.+detail*(.16-.49*abs(band));
        slope = detail*float2(x*.24,band*.38);
    }
    float back = 1.-step(0.,Facing);
    c *= (1.+.32*branch)*lerp(float3(.94,1.,.91),float3(1.35,1.24,1.32),back);
    scatter = Transmission*(1.-.51*branch);
    rough = .62+.11*back;
}
float wet = saturate(Wetness);
float3 color = saturate(c*(.91+.19*Randomness)*(1.-.23*wet));
Fibre = normalize(float3(slope,1.));
Grain = clamp(rough-.34*wet,.22,.96);
Glow = color*scatter*float3(1.24,1.,.66);
return color;
"""

SWAY = "if (Compliance<=0.) return float3(0.,0.,0.);\n" + COAST + """
float juvenile = 1.-smoothstep(230.,600.,HeightCm);
float start = lerp(ShaftLockCm,17.,juvenile);
float h = saturate((LocalCm.z-start)/max(70.,HeightCm-start));
float crown = h*h*(.71+.27*sin(1.16*t+phase)+.23*eddy);
float delay = phase+dot(LocalCm.xyz,float3(.011,.016,-.017));
float bough = Flex*(.62+.39*sin(3.19*t+delay)+.31*ripple);
float nearDetail = 1.-smoothstep(720.,3200.,distanceCm);
float flutter = Flex*Flex*nearDetail*sin(18.7*t+delay*3.1);
float2 xy = dir*(14.*crown+8.4*bough)+side*(3.9*bough+2.8*flutter);
float3 motion = float3(xy,3.1*flutter-.07*length(xy))*drive*(.63+.63*gust)*farFade;
""" + LIMIT
