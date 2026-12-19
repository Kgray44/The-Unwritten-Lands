"""Continuous soil and section response on the original Fracture charts."""
if __package__:
    from .Surfaces import replace_once
    from .Ridge import reviewed
else:
    from Surfaces import replace_once
    from Ridge import reviewed

BASE = "022b3396e7c54f0eb0ebecfeef028689691d1c0a0318bebfeae9368a4084b2cc"
PARAMS = {"FaciesMix": 1.}

# Only the four packed material fields, existing relief and dry-ground
# masks drive the response. Live rain and immersion have their own pass.
LAND = """
float viMix = saturate(FaciesMix)*veRegion*smoothstep(veLine,veLine+.90,heightM)
            * smoothstep(3.86,4.48,coastHeight)
            * (1.-smoothstep(0.,.0025,max(BankUV.x,BankUV.y)));
float viFloor = viMix*(1.-stone)*veCover;
float viMat = saturate(.08+1.04*veWetSoil+.19*veFines-.38*veTalus-.32*veSite.y);
float3 viDust = veSandstone*float3(.135,.092,.050)
              + veSlate*float3(.071,.069,.058)+veQuartz*float3(.124,.119,.099);
float3 viSoil = lerp(viDust,float3(.041,.063,.029),viMat);
"""

# Use the high, neutral clasts in the original procedural floor relief.
# Selectively reveal these through a dry skin or a damp mat.
# The filtered bed gradients break up the old periodic ochre-green marks.
DUFF = """
float viChip = saturate(21.*(vaBase.b-.52*vaBase.r)+1.32*vaHigh);
float viBreak = saturate(viMat+.26*green+.27*field.x+.33*bedTilt.x+.28*bedTilt.y
                       -.18*humus-.68*vaHigh);
float3 viGround = lerp(viDust,float3(.044,.074,.028),viBreak);
float viGrain = clamp(.10+7.75*vaBase.r-1.10*vaHigh+3.28*(vaPack.r-.89)
                    +.35*green+.55*bedTilt.x+.68*bedTilt.y+.20*field.w,.28,2.1);
float3 viGrit = vaBase*lerp(float3(1.,1.,1.),veMineral,.62);
vaFloor = lerp(vaFloor,lerp(viGround*viGrain,viGrit,viChip),viFloor);
vaCover = lerp(vaCover,viBreak*(1.-viChip),viFloor);
float viCrumb = viFloor*(.12*veQuartz+.06*veSlate-.055*veSandstone-.093*viBreak+.10*viChip);
"""

# A slate face carries closely spaced partings, quartzite carries larger
# blocks and deep transverse joints. Weight the two existing section
# footprints *after* filtering. Never rescale the UVs with lithology.
ROCK = """
    float viSize = viMix*(.19*veSlate-.20*veQuartz-.08*veSandstone);
    float viJoint = viMix*(.19*veQuartz+.06*veSlate-.21*veSandstone);
"""
STONE = """
    float3 viRock = veSandstone*float3(1.07,.86,.71)
                  + veSlate*float3(.51,.63,.74)+veQuartz*float3(.90,.94,.96);
    vfStone = lerp(vfStone,viRock,viMix);
"""
GRAD = """float2 grad = .79*tilt*rsqrt(max(.28,1.-dot(tilt,tilt)))
                        + .59*slope2*rsqrt(max(.28,1.-dot(slope2,slope2)));"""
MATTER = "vfMatter += (.58*small.ba+.42*large.ba)*w;"


def derive(source):
    code = reviewed(source,BASE)
    earth = "float veEarth = veLand*veCover;"
    code = replace_once(code,earth,earth+LAND)
    base = "base = lerp(base,vaFloor,vaAmount);"
    code = replace_once(code,base,DUFF+base)
    code = replace_once(code,"-3.1*vaTilt*","-3.1*(1.+viCrumb)*vaTilt*")
    code = replace_once(code,"veSoil,veEarth);","veSoil,veEarth*(1.-viFloor));")
    code = replace_once(code,"float veDistant = veEarth*(1.-veNear);",
                         "float veDistant = max(veEarth,viFloor)*(1.-veNear);")
    code = replace_once(code,"veSward*lerp(float3(1.,1.,1.),veMineral,.20)",
                         "lerp(veSward*lerp(float3(1.,1.,1.),veMineral,.20),viSoil,viFloor)")
    tilt = "    float3 veTilt = 0.;"
    code = replace_once(code,tilt,ROCK+tilt)
    if code.count(GRAD)!=2 or code.count(MATTER)!=2:
        raise ValueError("Expected two Fracture section charts")
    code = code.replace(GRAD,GRAD.replace(".79*","(.79+viSize)*").replace(".59*","(.59-viSize)*"))
    code = code.replace(MATTER,"vfMatter += ((.58+viSize)*small.ba+(.42-viSize)*large.ba)*w;")
    mineral = "    vcRockColor *= lerp(float3(1.,1.,1.),vfStone,veRegion);"
    code = replace_once(code,mineral,STONE+mineral)
    code = replace_once(code,"vgValue,vgStrength);","vgValue+viJoint*(vgValue-.86),vgStrength);")
    return replace_once(code,"*vgStrength*vgLocal;","*vgStrength*(1.+viJoint)*vgLocal;")
