"""Birch bark, alternate leaflet clusters and light branch motion in the common gust field."""
from Tissue import COAST, LIMIT

# Short shoots stagger across the rib. Broaden attachments at coarse footprints
# rather than retaining isolated leaf tips when the negative space is subpixel.
MASK = """
if (UV.x < 5.5 || UV.x > 9.5) return 1.;
float x = UV.x-(UV.x>7.5 ? 8.5 : 6.5);
float2 footprint = fwidth(UV);
float sharp = (1.-step(7.5,UV.x))*(1.-smoothstep(.05,.19,footprint.x+footprint.y));
float axis = abs(x);
float lane = UV.y*5.6 + Randomness + .49*step(0.,x) - axis*1.27;
float w = saturate((axis-.005)*2.14);
float leaf = .42*sqrt(saturate(4.*w*(1.-w)))*(1.16-.47*w);
float tooth = .034*abs(frac(w*9.)-.5);
float edge = min(.471-axis,leaf-abs(frac(lane)-.5)-tooth);
float rib = .038+min(.05,footprint.x*.62)-axis;
return saturate(.5+4.*lerp(.42-axis,max(edge,rib),sharp));
"""

SURFACE = """
float2 footprint = fwidth(UV);
float fine = 1.-smoothstep(.005,.048,footprint.x+footprint.y);
float3 c = Pigment.rgb;
float2 slope = 0.;
float rough = .76;
float trans = 0.;
if (UV.x<1.5) {
    // Periodic, broken horizontal lenticels and pale sheets on adult bark.
    float a = 6.2831853*UV.x;
    float y = UV.y+.008*sin(a*4.+7.*UV.y)+.002*sin(11.*a);
    float row = floor(27.*y);
    float id = frac(row*.618034+Randomness);
    float d = abs(frac(UV.x*5.+id)-.5);
    float cut = abs(frac(y*27.)-.5);
    float scar = (1.-smoothstep(.03,.139,cut))*(1.-smoothstep(.06,.13+.25*id,d));
    float panel = sin(8.3*y+1.7*sin(2.*a))+sin(17.*y+3.*a);
    float split = smoothstep(.37,.49,abs(frac(y*3.5+.04*sin(a*3.))-.5));
    float mature = smoothstep(.17,.4,c.r);
    float foot = mature*(1.-smoothstep(.47,1.67,UV.y));
    float fracture = smoothstep(.31,.47,abs(frac(13.*UV.x+.2*panel)-.5));
    c *= (1.+.079*panel)*(1.-fine*(.72*scar+.13*split))*(1.-foot*(.26+.43*fracture));
    slope = fine*float2(.27*foot*fracture,.24*scar-.12*split);
    rough = .61+.14*split+.09*foot;
} else if (UV.x>5.5) {
    float x = UV.x-(UV.x>9.5 ? 10.5 : (UV.x>7.5 ? 8.5 : 6.5));
    float y = UV.y;
    float rib = 1.-smoothstep(.003,.018,abs(x));
    float vein = abs(frac((y-.62*abs(x))*8.)-.5);
    float branch = fine*(rib+.46*(1.-smoothstep(.02,.11,vein)));
    float back = 1.-step(0.,Facing);
    c *= (1.+.39*branch)*lerp(float3(.87,1.,.91),float3(1.19,1.18,1.32),back);
    slope = fine*float2(.24*x,.11*vein);
    trans = Transmission*(1.-.37*branch);
    rough = .56+.16*back;
}
float wet = saturate(Wetness);
float3 result = saturate(c*(.93+.13*Randomness)*(1.-.23*wet));
Fibre = normalize(float3(slope,1.));
Glow = result*trans*float3(1.15,1.03,.71);
Grain = clamp(rough-.28*wet,.22,.96);
return result;
"""

SWAY = COAST + """
float h = saturate((LocalCm.z-ShaftLockCm)/max(66.,HeightCm-ShaftLockCm));
float crown = h*h*(.79+.29*sin(1.63*t+phase)+.19*eddy);
float delay = phase+dot(LocalCm.xyz,float3(.018,-.021,.012));
float bend = Flex*(.86+.54*sin(3.7*t+delay)+.35*ripple);
float nearFade = 1.-smoothstep(680.,3000.,distanceCm);
float flutter = Flex*Flex*nearFade*sin(t*22.7+3.15*delay);
float2 xy = dir*(16.*crown+7.*bend)+side*(4.1*bend+2.35*flutter);
float3 motion = float3(xy,3.35*flutter-.072*length(xy))*drive*(.62+.61*gust)*farFade;
""" + LIMIT
