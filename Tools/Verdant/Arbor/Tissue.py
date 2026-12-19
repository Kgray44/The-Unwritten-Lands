"""Inline UE material code. No textures or per-tick plant components."""
from WindField import FIELD


# Use a separate cheap mask so the shadow pass needs no bark shading.
MASK = """
if (UV.x < 5.5 || UV.x > 9.5) return 1.;
float x = UV.x - (UV.x > 7.5 ? 8.5 : 6.5);
float r = abs(x);
float t = UV.y;
float dx = fwidth(x) + .6*fwidth(t);
float twigDetail = 1.-smoothstep(.033,.16,dx);
float needleDetail = 1.-smoothstep(.005,.027,dx);
float phase = Randomness + .47*step(0.,x);
float lane = t*(7.+2.*Randomness) - r*(2.3+1.5*t) + phase;
float2 jitter = frac((floor(lane)+phase)*float2(.618034,.41421));
float rib = abs(frac(lane)-.5+.12*(jitter.x-.5));
float reach = .45 + twigDetail*(.13*(jitter.y-.5) - .18*rib);
float outer = reach-r;
float stagger = frac(phase+floor(lane)*.37);
float needle = abs(frac(r*(34.+8.*jitter.x)-rib*1.57+stagger)-.5);
float whisker = min(.47-rib-.16*r, .40-needle-.49*rib);
float frond = min(.45-rib-.13*r, lerp(.21,max(.105-rib,whisker),needleDetail));
return saturate(.5 + 4.*max(.036-r, min(outer,lerp(.15,frond,twigDetail))));
"""

SURFACE = """
float3 c = Pigment.rgb;
float2 bump = 0.;
float scatter = 0.;
float rough = .79;
float2 footprint = fwidth(UV);
float t = UV.y;
float fine = 1.-smoothstep(.006,.051,footprint.x+footprint.y);
if (UV.x < 1.5) {
    // Broken overlapping scales. Periodic around the trunk, in axial metres.
    float a = 6.2831853*UV.x;
    float drift = .42*sin(5.*a+8.*t)+.22*sin(13.*a-13.*t);
    float2 shell = float2(UV.x*23.+drift, t*9.+.24*sin(8.*a+19.*t));
    shell.x -= floor(shell.x/23.)*23.;
    float2 cell = floor(shell);
    shell.y += .73*frac(cell.x*.618);
    float2 k = frac(shell)-.5;
    float tone = frac(dot(floor(shell),float2(.75487,.56984)));
    float2 edge = float2(abs(k.x),abs(k.y+.23*k.x*(tone-.5)));
    float lip = smoothstep(.31,.49,max(edge.x,edge.y*.89+edge.x*.18));
    float cut = sin(83.*a+6.*sin(12.*a+11.*t)+4.*sin(38.*t+a));
    float exposure = saturate(lip+.17*cut);
    float3 plate = c*(.81+.42*tone+.08*cut);
    float3 cleft = c*float3(.69,.42,.32);
    c = lerp(c,lerp(plate,cleft,exposure),fine);
    bump = fine*(.37*k + float2(.10*cut,0.)+.26*lip*sign(k));
    rough += fine*(.12*lip-.09*tone);
} else if (UV.x < 5.5) {
    float plates = sin(31.415926*UV.x+317.*t);
    c *= 1.+fine*.12*plates;
    bump.x = fine*.14*plates;
} else {
    float x = UV.x-(UV.x>9.5 ? 10.5 : (UV.x>7.5 ? 8.5 : 6.5));
    float lane = t*(7.+2.*Randomness)-abs(x)*(2.3+1.5*t)+Randomness+.47*step(0.,x);
    float rib = frac(lane)-.5;
    float axis = (1.-smoothstep(.01,.04,abs(x)))*fine*step(UV.x,7.5);
    c *= .92+.23*t+fine*(.14-.33*abs(rib));
    c *= lerp(float3(1.,1.,1.),float3(1.44,.49,.42),axis);
    c *= lerp(float3(.83,.94,.88),float3(1.07,1.,.91),step(0.,Facing));
    bump = fine*float2(.34*x,.42*rib);
    scatter = saturate(Transmission)*(1.-axis);
    rough = .64+.09*abs(x);
}
float wet = saturate(Wetness);
float shift = (Randomness-.5)*.24;
float3 result = saturate(c*(1.-.26*wet)*float3(1.+shift,1.+.56*shift,1.-.45*shift));
Glow = result*scatter*float3(1.13,1.,.72);
Fibre = normalize(float3(bump,1.));
Grain = clamp(rough-.33*wet,.24,.95);
return result;
"""

# LivingLandscape::Weather writes Wind.xy (m/s), Wind.z (gust envelope),
# Epoch (server minus game seconds), Wetness and Response on its shared MID.
COAST = """
float speed = length(Wind.xy);
if (speed<.001 || LocalCm.z<1.) return float3(0.,0.,0.);
FDFMatrix frameArbor = GetInstanceToWorldDF(Parameters);
float2 centre = frameArbor.M[3].xy + frameArbor.PostTranslation.xy;
float distanceCm = distance(EyeCm.xy,centre);
float farFade = 1.-smoothstep(8500.,13500.,distanceCm);
if (farFade <= 0.) return float3(0.,0.,0.);
float2 dir = Wind.xy/speed;
float2 side = float2(-dir.y,dir.x);
float seconds = Clock+Epoch;
""" + FIELD + """
float drive = saturate(speed/16.) * saturate(Response*Compliance);
float gust = front*saturate(Wind.z);
float phase = Randomness*6.283185;
float t = seconds-dot(centre,dir)/1180.;
"""
LIMIT = """// Project onto the rotated instance axes before limiting the motion in mesh
// space. Tiny, non-uniformly scaled trees must stay inside the same padding.
float3x3 axes = (float3x3)frameArbor.M;
float3 axisLength = max(.0001,float3(length(axes[0]),length(axes[1]),length(axes[2])));
float smallest = min(axisLength.x,min(axisLength.y,axisLength.z));
float3 inMesh = mul(axes,motion)*smallest/(axisLength*axisLength);
return mul(clamp(inMesh,float3(-34.,-34.,-7.),float3(34.,34.,7.)),axes);
"""

SWAY = COAST + """\
float h = saturate((LocalCm.z-420.)/max(100.,HeightCm-420.));
float slow = sin(1.39*t+phase)+.38*sin(2.16*t+1.4*phase);
float2 crown = dir*(.79+.35*slow+.29*eddy)+side*(.19*slow+.24*eddy);
float offsetPhase = phase+dot(LocalCm.xyz,float3(.012,-.017,.009));
float bend = .7*sin(3.5*t+offsetPhase)+.51*ripple;
float nearFade = 1.-smoothstep(950.,4600.,distanceCm);
float tremor = nearFade*Flex*Flex*sin(t*13.73+3.1*offsetPhase);
float2 arm = dir*(.68+.41*bend)+side*(.54*bend+.22*tremor);
float2 xy = crown*(12.*h*h)+arm*(9.*Flex);
float z = (3.7*bend+1.6*tremor)*Flex-.053*length(xy);
float3 motion = float3(xy,z)*drive*(.64+.58*gust)*farFade;
""" + LIMIT
